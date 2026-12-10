/*
 * Fichier : Intersection.cpp
 * Auteur  : [TON NOM]
 */
#include "Intersection.h"
#include "pins.h"
#include "config.h"

// Sept phases originales. Le controleur ajoute le degagement apres la fleche.
static const Phase PHASES[] = {
  // nom                       A=Ouest                B=Est                  C=Nord/Sud      pietons O/E          pietons N/S          duree
  {"Gauche protege Ouest/Est",  EtatFeu::ROUGE_FLECHE, EtatFeu::ROUGE_FLECHE, EtatFeu::ROUGE, EtatPieton::ARRET,   EtatPieton::ARRET,   DUREE_GAUCHE_OE_MS},
  {"Vert Ouest/Est",            EtatFeu::VERT,         EtatFeu::VERT,         EtatFeu::ROUGE, EtatPieton::MARCHE,  EtatPieton::ARRET,   DUREE_VERT_OE_MS},
  {"Jaune Ouest/Est",           EtatFeu::JAUNE,        EtatFeu::JAUNE,        EtatFeu::ROUGE, EtatPieton::CLIGNOTE, EtatPieton::ARRET, DUREE_JAUNE_MS},
  {"Tout rouge",          EtatFeu::ROUGE,        EtatFeu::ROUGE,        EtatFeu::ROUGE, EtatPieton::ARRET,   EtatPieton::ARRET,   DUREE_TOUT_ROUGE_MS},
  {"Vert Nord/Sud",              EtatFeu::ROUGE,        EtatFeu::ROUGE,        EtatFeu::VERT,  EtatPieton::ARRET,  EtatPieton::MARCHE,   DUREE_VERT_NS_MS},
  {"Jaune Nord/Sud",             EtatFeu::ROUGE,        EtatFeu::ROUGE,        EtatFeu::JAUNE, EtatPieton::ARRET, EtatPieton::CLIGNOTE,  DUREE_JAUNE_MS},
  {"Tout rouge",          EtatFeu::ROUGE,        EtatFeu::ROUGE,        EtatFeu::ROUGE, EtatPieton::ARRET,   EtatPieton::ARRET,   DUREE_TOUT_ROUGE_MS},
};
static const uint8_t NB_PHASES = sizeof(PHASES) / sizeof(PHASES[0]);

Intersection::Intersection()
    : _feuA(PIN_FEU_A_ROUGE, PIN_FEU_A_JAUNE, PIN_FEU_A_VERT, PIN_FEU_A_FLECHE),
      _feuB(PIN_FEU_B_ROUGE, PIN_FEU_B_JAUNE, PIN_FEU_B_VERT, PIN_FEU_B_FLECHE),
      _feuC(PIN_FEU_C_ROUGE, PIN_FEU_C_JAUNE, PIN_FEU_C_VERT),
      _pieton1(PIN_PIETON_1),
      _pieton2(PIN_PIETON_2),
      _pieton3(PIN_PIETON_3),
      _pieton4(PIN_PIETON_4) {}

void Intersection::begin() {
  _feuA.begin();
  _feuB.begin();
  _feuC.begin();
  _pieton1.begin();
  _pieton2.begin();
  _pieton3.begin();
  _pieton4.begin();

  // Etat de depart securitaire : tout rouge
  _feuA.setEtat(EtatFeu::ROUGE);
  _feuB.setEtat(EtatFeu::ROUGE);
  _feuC.setEtat(EtatFeu::ROUGE);
  _pieton1.setEtat(EtatPieton::ARRET);
  _pieton2.setEtat(EtatPieton::ARRET);
  _pieton3.setEtat(EtatPieton::ARRET);
  _pieton4.setEtat(EtatPieton::ARRET);
}

void Intersection::appliquerPhase(uint8_t index) {
  const Phase& p = PHASES[index];
  _feuA.setEtat(p.etatA);
  _feuB.setEtat(p.etatB);
  _feuC.setEtat(p.etatC);
  // PA4/PA6 suivent les verts PA1/PC2 ; PA5/PA7 suivent le vert PC6
  _pieton1.setEtat(p.pietonsEstOuest);
  _pieton3.setEtat(p.pietonsEstOuest);
  _pieton2.setEtat(p.pietonsNordSud);
  _pieton4.setEtat(p.pietonsNordSud);
}

void Intersection::actualiserPietons() {
  _pieton1.actualiser();
  _pieton2.actualiser();
  _pieton3.actualiser();
  _pieton4.actualiser();
}

uint8_t Intersection::nbPhases() {
  return NB_PHASES;
}

const Phase& Intersection::phase(uint8_t index) {
  return PHASES[index];
}
// Ajout supervision : bit 0 rouge, bit 1 jaune, bit 2 vert, bit 3 fleche.
static uint8_t masqueFeu(EtatFeu etat) {
  switch (etat) {
    case EtatFeu::ROUGE: return 1;
    case EtatFeu::JAUNE: return 2;
    case EtatFeu::VERT: return 4;
    case EtatFeu::ROUGE_FLECHE: return 8;
    default: return 0;
  }
}

void Intersection::lireEtatWeb(uint8_t (&feux)[3], uint8_t& pietons,
                              uint8_t& clignotants) const {
  feux[0] = masqueFeu(_feuA.getEtat());
  feux[1] = masqueFeu(_feuB.getEtat());
  feux[2] = masqueFeu(_feuC.getEtat());
  const FeuPieton* passages[] = {&_pieton1, &_pieton2, &_pieton3, &_pieton4};
  pietons = 0;
  clignotants = 0;
  for (uint8_t i = 0; i < 4; ++i) {
    if (passages[i]->vertAllume()) pietons |= (1U << i);
    if (passages[i]->getEtat() == EtatPieton::CLIGNOTE) clignotants |= (1U << i);
  }
}

// Seule la tache Intersection commande ces sorties pendant le fonctionnement.
void Intersection::toutRouge(bool allume) {
  _pieton1.setEtat(EtatPieton::ARRET);
  _pieton2.setEtat(EtatPieton::ARRET);
  _pieton3.setEtat(EtatPieton::ARRET);
  _pieton4.setEtat(EtatPieton::ARRET);
  const EtatFeu etat = allume ? EtatFeu::ROUGE : EtatFeu::ETEINT;
  _feuA.setEtat(etat); _feuB.setEtat(etat); _feuC.setEtat(etat);
}

void Intersection::restaurerPhase(uint8_t index, uint8_t clignotants) {
  appliquerPhase(index);
  // Reprendre uniquement les clignotements deja actifs avant l'urgence.
  FeuPieton* passages[] = {&_pieton1, &_pieton2, &_pieton3, &_pieton4};
  for (uint8_t i = 0; i < 4; ++i) {
    if (clignotants & (1U << i)) {
      passages[i]->setEtat(EtatPieton::MARCHE);
      passages[i]->setEtat(EtatPieton::CLIGNOTE);
    }
  }
}
