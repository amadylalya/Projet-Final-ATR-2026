/*
 * Fichier : main.cpp
 * Auteur  : [TON NOM]
 * Role    : Point d'entree. Cree les taches FreeRTOS :
 *           - tacheIntersection (coeur 1) : deroule la sequence des feux
 *           - tacheMoniteur     (coeur 0) : recoit les changements de phase
 *                                           par une file d'attente et les affiche
 */
#include <Arduino.h>
#include "config.h"
#include "Intersection.h"
#include "pins.h"
#include "EtatWeb.h"
#include "ServeurWeb.h"
#include "Securite.h"
#include <esp_task_wdt.h>
#include <esp_idf_version.h>
#include <esp_system.h>
#include <freertos/queue.h>

// Message envoye de la tache intersection vers la tache moniteur
struct MessagePhase {
  uint8_t  indexPhase;
  uint32_t horodatageMs;
  ModeATR mode;
  uint8_t boutons;
};

static Intersection intersection;
static Securite securite;
static bool redemarrageWatchdog = false;
static const char* nomMode(ModeATR mode) {
  switch (mode) {
    case ModeATR::CONFLIT: return "conflit";
    case ModeATR::URGENCE: return "urgence";
    case ModeATR::DEGAGEMENT: return "degagement";
    default: return "normal";
  }
}
static QueueHandle_t fileMessages = nullptr;
// Ajout Web : l'intersection est seule a produire ces donnees.
static QueueHandle_t fileEtatWeb = nullptr;
static ServeurWeb serveurWeb;
static EtatWeb etatWeb{};

static void publierEtatWeb(uint8_t phase, uint8_t demandes, uint32_t resteMs) {
  if (!fileEtatWeb) return;
  etatWeb.phase = phase;
  etatWeb.demandes = demandes;
  etatWeb.resteMs = resteMs;
  etatWeb.captureMs = millis();
  intersection.lireEtatWeb(etatWeb.feux, etatWeb.pietons, etatWeb.clignotants);
  xQueueOverwrite(fileEtatWeb, &etatWeb); // ne bloque pas la circulation
}

static String fournirEtatWeb() {
  EtatWeb copie{};
  if (!fileEtatWeb || xQueuePeek(fileEtatWeb, &copie, 0) != pdTRUE) return "";
  const uint32_t age = millis() - copie.captureMs;
  // Une capture trop ancienne ne doit pas etre presentee comme du direct.
  if (age > 1500) return "";
  const uint32_t reste = copie.mode == ModeATR::URGENCE ? copie.resteMs :
      (age < copie.resteMs ? copie.resteMs - age : 0);
  char json[640];
  snprintf(json, sizeof(json),
    "{\"phase\":%u,\"nom\":\"%s\",\"resteMs\":%lu,"
    "\"mode\":\"%s\",\"watchdog\":%s,\"entreeConflit\":%s,\"entreeUrgence\":%s,\"resetRecent\":%s,"
    "\"feux\":[%u,%u,%u],\"pietons\":%u,\"clignotants\":%u,"
    "\"demandes\":%u,\"signauxRecus\":%u,\"dernierMasque\":%u,"
    "\"agesMs\":[%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu]}",
    (unsigned)copie.phase, Intersection::phase(copie.phase).nom, (unsigned long)reste,
    nomMode(copie.mode), copie.watchdog ? "true" : "false",
    copie.entreeConflit ? "true" : "false", copie.entreeUrgence ? "true" : "false",
    copie.resetRecent ? "true" : "false",
    (unsigned)copie.feux[0], (unsigned)copie.feux[1], (unsigned)copie.feux[2],
    (unsigned)copie.pietons, (unsigned)copie.clignotants, (unsigned)copie.demandes,
    (unsigned)copie.signauxRecus, (unsigned)copie.dernierMasque,
    (unsigned long)(copie.captureMs - copie.dernierSignalMs[0] + age),
    (unsigned long)(copie.captureMs - copie.dernierSignalMs[1] + age),
    (unsigned long)(copie.captureMs - copie.dernierSignalMs[2] + age),
    (unsigned long)(copie.captureMs - copie.dernierSignalMs[3] + age),
    (unsigned long)(copie.captureMs - copie.dernierSignalMs[4] + age),
    (unsigned long)(copie.captureMs - copie.dernierSignalMs[5] + age),
    (unsigned long)(copie.captureMs - copie.dernierSignalMs[6] + age),
    (unsigned long)(copie.captureMs - copie.dernierSignalMs[7] + age));
  return String(json);
}

static TaskHandle_t handleTacheIntersection = nullptr;
static TaskHandle_t handleTacheMoniteur = nullptr;

static constexpr uint8_t MASQUE_PB0 = 1U << 0;
static constexpr uint8_t MASQUE_PB1 = 1U << 1;
static constexpr uint8_t MASQUE_PB2 = 1U << 2;
static constexpr uint8_t MASQUE_PB3 = 1U << 3;
static constexpr uint8_t MASQUE_PB4 = 1U << 4;
static constexpr uint8_t MASQUE_PB5 = 1U << 5;
static constexpr uint8_t MASQUE_PB6 = 1U << 6;
static constexpr uint8_t MASQUE_PB7 = 1U << 7;

static constexpr uint8_t DEMANDES_VEH_OUEST_EST = MASQUE_PB0 | MASQUE_PB2;
static constexpr uint8_t DEMANDES_VEH_NORD_SUD = MASQUE_PB1 | MASQUE_PB3;
static constexpr uint8_t DEMANDES_PIET_OUEST_EST = MASQUE_PB4 | MASQUE_PB6;
static constexpr uint8_t DEMANDES_PIET_NORD_SUD = MASQUE_PB5 | MASQUE_PB7;
static constexpr uint8_t DEMANDES_OUEST_EST =
    DEMANDES_VEH_OUEST_EST | DEMANDES_PIET_OUEST_EST;
static constexpr uint8_t DEMANDES_NORD_SUD =
    DEMANDES_VEH_NORD_SUD | DEMANDES_PIET_NORD_SUD;

static const uint8_t BROCHES_BOUTONS[] = {
  PIN_BOUTON_VEH_OUEST, PIN_BOUTON_VEH_NORD,
  PIN_BOUTON_VEH_EST, PIN_BOUTON_VEH_SUD,
  PIN_BOUTON_PIET_OUEST, PIN_BOUTON_PIET_NORD,
  PIN_BOUTON_PIET_EST, PIN_BOUTON_PIET_SUD
};

static void lireDemandesBoutons(uint8_t& demandes) {
  uint8_t nouvellesDemandes = 0;
  for (uint8_t i = 0; i < sizeof(BROCHES_BOUTONS); ++i) {
    if (digitalRead(BROCHES_BOUTONS[i]) == HIGH) {
      nouvellesDemandes |= static_cast<uint8_t>(1U << i);
    }
  }

  if (nouvellesDemandes != 0) {
    // Memoriser le signal brut AVANT la remise a zero de la bascule.
    // Meme si la demande est servie aussitot, elle reste visible sur le Web.
    const uint32_t maintenantMs = millis();
    etatWeb.signauxRecus |= nouvellesDemandes;
    etatWeb.dernierMasque = nouvellesDemandes;
    for (uint8_t i = 0; i < 8; ++i) {
      if (nouvellesDemandes & (1U << i)) etatWeb.dernierSignalMs[i] = maintenantMs;
    }

    const uint8_t nouveaux = nouvellesDemandes & static_cast<uint8_t>(~demandes);
    if (nouveaux != 0) {
      MessagePhase message = {etatWeb.phase, millis(), etatWeb.mode, nouveaux};
      xQueueSend(fileMessages, &message, 0);
    }
    demandes |= nouvellesDemandes;
    digitalWrite(PIN_RESET_BASCULE, LOW);
    delayMicroseconds(1000);
    digitalWrite(PIN_RESET_BASCULE, HIGH);
  }
}

static bool demandeConcurrence(uint8_t indexPhase, uint8_t demandes) {
  switch (indexPhase) {
    case 0:
      return demandes != 0;
    case 1:
      return (demandes & DEMANDES_NORD_SUD) != 0;
    case 4:
      return (demandes & DEMANDES_OUEST_EST) != 0;
    default:
      return false;
  }
}

static void marquerDemandesServies(uint8_t indexPhase, uint8_t& demandes) {
  if (indexPhase == 1) {
    demandes &= static_cast<uint8_t>(~DEMANDES_OUEST_EST);
  } else if (indexPhase == 4) {
    demandes &= static_cast<uint8_t>(~DEMANDES_NORD_SUD);
  }
}

static uint8_t choisirPhaseSuivante(uint8_t indexPhase, uint8_t demandes) {
  // Alternance equitable : l'axe qui vient de passer est servi en dernier.
  if (indexPhase == 3) {            // Ouest/Est vient de passer
    if ((demandes & DEMANDES_NORD_SUD) != 0) {
      return 4;
    }
    if ((demandes & DEMANDES_OUEST_EST) != 0) {
      return 1;
    }
  } else if (indexPhase == 6) {     // Nord/Sud vient de passer
    if ((demandes & DEMANDES_OUEST_EST) != 0) {
      return 1;
    }
    if ((demandes & DEMANDES_NORD_SUD) != 0) {
      return 4;
    }
  }
  return (indexPhase + 1) % Intersection::nbPhases();
}

static uint8_t phaseApresAttente(uint8_t indexPhase, uint8_t demandes) {
  if (indexPhase == 0) {
    if ((demandes & DEMANDES_NORD_SUD) != 0) {
      return 4; // quitter le virage protege via un rouge integral, sans jaune fictif
    }
    if ((demandes & DEMANDES_OUEST_EST) != 0) {
      return 1;
    }
  } else if (indexPhase == 1 && (demandes & DEMANDES_NORD_SUD) != 0) {
    return 2;
  } else if (indexPhase == 4 && (demandes & DEMANDES_OUEST_EST) != 0) {
    return 5;
  }
  return choisirPhaseSuivante(indexPhase, demandes);
}

// Le controleur est l'unique proprietaire des sorties. Les pauses ne bloquent
// ni la lecture des boutons ni l'alimentation du watchdog.
static void annoncer(uint8_t phase, ModeATR mode) {
  MessagePhase message = {phase, millis(), mode, 0};
  xQueueSend(fileMessages, &message, 0);
}

static void tacheIntersection(void* parametre) {
  uint8_t index = 0, demandes = 0, clignotantsAvantPause = 0;
  uint32_t reste = Intersection::phase(index).dureeMs, ecoule = 0;
  uint32_t precedent = millis(), debutMode = precedent, prochainCligno = precedent;
  uint32_t dernierReset = 0;
  bool resetVu = false, dureeReduite = false, rougeAllume = true;
  ModeATR mode = redemarrageWatchdog ? ModeATR::CONFLIT : ModeATR::DEGAGEMENT;
  intersection.toutRouge();
  // En cas d'echec d'inscription, rester au rouge au lieu de circuler sans surveillance.
  if (esp_task_wdt_add(nullptr) != ESP_OK) {
    Serial.println("Echec inscription watchdog Intersection : tout rouge.");
    vTaskDelete(nullptr); return;
  }
  etatWeb.watchdog = true;
  annoncer(index, mode);
  for (;;) {
    // L'interruption debloque immediatement ce semaphore; en temps normal,
    // le sondage reste periodique (10 ms, au minimum un tick).
    TickType_t delai = pdMS_TO_TICKS(PERIODE_SONDAGE_BOUTONS_MS);
    const bool signal = securite.attendreConflit(delai ? delai : 1);
    const uint32_t maintenant = millis();
    const uint32_t delta = maintenant - precedent;
    precedent = maintenant;
    const bool conflit = securite.conflitActif();
    const bool urgence = securite.urgenceActive();
    const bool reset = securite.resetAppuye(maintenant);
    if (reset) { dernierReset = maintenant; resetVu = true; }
    etatWeb.entreeConflit = conflit;
    etatWeb.entreeUrgence = urgence;
    etatWeb.resetRecent = resetVu && maintenant - dernierReset < 3000;

    // Comptabiliser uniquement le temps passe dans la phase normale.
    if (mode == ModeATR::NORMAL) {
      const uint32_t avance = delta < reste ? delta : reste;
      reste -= avance; ecoule += avance;
    }
    // Le conflit est prioritaire et memorise meme si le bouton est relache.
    if (signal || conflit) {
      if (mode != ModeATR::CONFLIT) {
        mode = ModeATR::CONFLIT; debutMode = maintenant; rougeAllume = true;
        intersection.toutRouge(); annoncer(index, mode);
      }
    }
    if (mode == ModeATR::CONFLIT) {
      if (reset && !conflit && !signal) {
        // Nouveau cycle, effacement des demandes precedentes. PC7 reste la RAZ
        // des bascules PB; ce n'est pas l'entree de rearmement de securite.
        digitalWrite(PIN_RESET_BASCULE, LOW);
        delayMicroseconds(1000);
        digitalWrite(PIN_RESET_BASCULE, HIGH);
        demandes = 0; index = 0; reste = Intersection::phase(index).dureeMs;
        ecoule = 0; dureeReduite = false; clignotantsAvantPause = 0;
        mode = urgence ? ModeATR::URGENCE : ModeATR::DEGAGEMENT;
        debutMode = maintenant; intersection.toutRouge(); annoncer(index, mode);
      } else if (maintenant - debutMode >= PERIODE_ROUGE_CLIGNOTE_MS) {
        debutMode = maintenant; rougeAllume = !rougeAllume;
        intersection.toutRouge(rougeAllume);
      }
    } else if (urgence) {
      if (mode != ModeATR::URGENCE) {
        if (mode == ModeATR::NORMAL) {
          uint8_t feux[3], pietons;
          intersection.lireEtatWeb(feux, pietons, clignotantsAvantPause);
        }
        mode = ModeATR::URGENCE; debutMode = maintenant;
        intersection.toutRouge(); annoncer(index, mode);
      }
    } else if (mode == ModeATR::URGENCE) {
      // Le temps restant et la phase ont ete conserves. Avant la reprise,
      // imposer un rouge integral d'une seconde, sans avancer le compteur.
      mode = ModeATR::DEGAGEMENT; debutMode = maintenant;
      intersection.toutRouge(); annoncer(index, mode);
    } else if (mode == ModeATR::DEGAGEMENT) {
      if (maintenant - debutMode >= DUREE_TOUT_ROUGE_MS) {
        mode = ModeATR::NORMAL;
        // Si l'urgence est arrivee a la fin exacte de la phase, ne pas
        // rallumer brievement cette phase expiree lors de la reprise.
        if (reste == 0) {
          index = phaseApresAttente(index, demandes);
          reste = Intersection::phase(index).dureeMs;
          ecoule = 0; dureeReduite = false; clignotantsAvantPause = 0;
        }
        intersection.restaurerPhase(index, clignotantsAvantPause);
        clignotantsAvantPause = 0;
        prochainCligno = maintenant + PERIODE_CLIGNOTE_MS;
        annoncer(index, mode);
      }
    }

    etatWeb.mode = mode;
    etatWeb.phase = index;
    lireDemandesBoutons(demandes);
    if (mode == ModeATR::NORMAL) {
      marquerDemandesServies(index, demandes);
      if (!dureeReduite && demandeConcurrence(index, demandes)) {
        uint32_t nouveauReste = DELAI_REDUCTION_DEMANDE_MS;
        if ((index == 1 || index == 4) && ecoule < DUREE_MIN_MARCHE_PIETON_MS) {
          const uint32_t minimum = DUREE_MIN_MARCHE_PIETON_MS - ecoule;
          if (minimum > nouveauReste) nouveauReste = minimum;
        }
        if (nouveauReste < reste) reste = nouveauReste;
        dureeReduite = true;
      }
      if (static_cast<int32_t>(maintenant - prochainCligno) >= 0) {
        intersection.actualiserPietons();
        prochainCligno = maintenant + PERIODE_CLIGNOTE_MS;
      }
      if (reste == 0) {
        const uint8_t ancien = index;
        index = phaseApresAttente(index, demandes);
        reste = Intersection::phase(index).dureeMs;
        ecoule = 0; dureeReduite = false;
        // Les phases 3 et 6 sont deja des tout-rouges. On ajoute aussi une
        // seconde apres le virage protege avant d'autoriser un autre mouvement.
        if (ancien == 0) {
          mode = ModeATR::DEGAGEMENT; debutMode = maintenant;
          intersection.toutRouge();
        } else {
          intersection.appliquerPhase(index);
          prochainCligno = maintenant + PERIODE_CLIGNOTE_MS;
        }
        annoncer(index, mode);
      }
    }
    etatWeb.mode = mode;
    uint32_t affiche = reste;
    if (mode == ModeATR::CONFLIT) affiche = 0;
    if (mode == ModeATR::DEGAGEMENT) {
      uint32_t t = maintenant - debutMode;
      affiche = t < DUREE_TOUT_ROUGE_MS ? DUREE_TOUT_ROUGE_MS - t : 0;
    }
    publierEtatWeb(index, demandes, affiche);
    // Toutes les branches (normal, urgence, conflit) passent ici.
    ESP_ERROR_CHECK(esp_task_wdt_reset());
  }
}

static void tacheMoniteur(void* parametre) {
  if (esp_task_wdt_add(nullptr) != ESP_OK) {
    Serial.println("Echec inscription watchdog Moniteur.");
    vTaskDelete(nullptr); return;
  }
  MessagePhase message;
  for (;;) {
    // Ne pas attendre indefiniment la file : il faut aussi nourrir le watchdog
    // pendant une phase longue ou un arret d'urgence.
    if (xQueueReceive(fileMessages, &message, pdMS_TO_TICKS(250)) == pdTRUE) {
      if (message.boutons) {
        Serial.printf("[%lu ms] Bouton(s) PB : 0x%02X\n", (unsigned long)message.horodatageMs, message.boutons);
      } else {
        Serial.printf("[%lu ms] Mode %s | Phase %u : %s | coeur %d\n",
          (unsigned long)message.horodatageMs, nomMode(message.mode), message.indexPhase,
          Intersection::phase(message.indexPhase).nom, xPortGetCoreID());
      }
    }
    ESP_ERROR_CHECK(esp_task_wdt_reset());
  }
}

static bool initialiserWatchdog() {
#if ESP_IDF_VERSION_MAJOR >= 5
  esp_task_wdt_config_t config{};
  config.timeout_ms = WATCHDOG_SECONDES * 1000;
  config.idle_core_mask = 3;
  config.trigger_panic = true;
  esp_err_t resultat = esp_task_wdt_init(&config);
  if (resultat == ESP_ERR_INVALID_STATE) resultat = esp_task_wdt_reconfigure(&config);
  return resultat == ESP_OK;
#else
  // Le projet fourni a ete compile avec ESP-IDF 4.4.7.
  return esp_task_wdt_init(WATCHDOG_SECONDES, true) == ESP_OK;
#endif
}

void setup() {
  Serial.begin(115200);
  intersection.begin();
  for (uint8_t pin : BROCHES_BOUTONS) pinMode(pin, INPUT_PULLDOWN);
  pinMode(PIN_RESET_BASCULE, OUTPUT);
  digitalWrite(PIN_RESET_BASCULE, HIGH);
  const esp_reset_reason_t raison = esp_reset_reason();
  redemarrageWatchdog = raison == ESP_RST_TASK_WDT || raison == ESP_RST_INT_WDT ||
                         raison == ESP_RST_WDT || raison == ESP_RST_PANIC;
  fileMessages = xQueueCreate(TAILLE_FILE_MESSAGES, sizeof(MessagePhase));
  fileEtatWeb = xQueueCreate(1, sizeof(EtatWeb));
  if (!fileMessages || !fileEtatWeb || !securite.begin() || !initialiserWatchdog()) {
    Serial.println("Erreur initialisation : tout rouge."); return;
  }
  if (xTaskCreatePinnedToCore(tacheMoniteur, "Moniteur", PILE_TACHE_OCTETS,
      nullptr, PRIORITE_MONITEUR, &handleTacheMoniteur, COEUR_MONITEUR) != pdPASS) {
    Serial.println("Erreur tache Moniteur : tout rouge."); return;
  }
  if (xTaskCreatePinnedToCore(tacheIntersection, "Intersection", PILE_TACHE_OCTETS,
      nullptr, PRIORITE_INTERSECTION, &handleTacheIntersection, COEUR_INTERSECTION) != pdPASS) {
    Serial.println("Erreur tache Intersection : tout rouge."); return;
  }
  if (!serveurWeb.demarrer(fournirEtatWeb)) Serial.println("Web indisponible : la circulation continue.");
}
void loop() { vTaskDelay(pdMS_TO_TICKS(1000)); }
