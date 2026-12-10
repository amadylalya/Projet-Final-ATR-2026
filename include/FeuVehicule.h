/*
 * Fichier : FeuVehicule.h
 * Auteur  : [TON NOM]
 * Role    : Actionneur - feu de circulation pour vehicules
 *           (rouge, jaune, vert et fleche de virage a gauche optionnelle).
 */
#pragma once
#include <Arduino.h>
#include "types.h"

class FeuVehicule {
 public:
  static constexpr uint8_t PIN_AUCUNE = 0xFF;

  FeuVehicule(uint8_t pinRouge, uint8_t pinJaune, uint8_t pinVert,
              uint8_t pinFleche = PIN_AUCUNE);

  void begin();                    // configure les broches en sortie
  void setEtat(EtatFeu etat);
  EtatFeu getEtat() const;

 private:
  void ecrire(bool rouge, bool jaune, bool vert, bool fleche);

  uint8_t _pinRouge;
  uint8_t _pinJaune;
  uint8_t _pinVert;
  uint8_t _pinFleche;
  EtatFeu _etat;
};
