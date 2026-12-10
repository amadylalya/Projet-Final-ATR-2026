// Auteur de la contribution Web : a completer
#pragma once
#include <stdint.h>

// Instantane POD transmis par une file FreeRTOS de longueur 1.
// Aucun acces aux GPIO depuis la tache Web.
enum class ModeATR : uint8_t { NORMAL, CONFLIT, URGENCE, DEGAGEMENT };

struct EtatWeb {
  ModeATR mode;
  bool watchdog;
  bool entreeConflit;
  bool entreeUrgence;
  bool resetRecent;
  uint8_t phase;
  uint8_t feux[3]; // A Ouest, B Est, C Nord et Sud
  uint8_t pietons; // PA4, PA5, PA6, PA7 : 1 = vert
  uint8_t clignotants;
  uint8_t demandes; // demandes encore memorisees par le programme
  uint8_t signauxRecus; // historique depuis le demarrage
  uint8_t dernierMasque;
  uint32_t dernierSignalMs[8]; // dernier signal detecte pour chaque PB
  uint32_t resteMs;
  uint32_t captureMs;
};
