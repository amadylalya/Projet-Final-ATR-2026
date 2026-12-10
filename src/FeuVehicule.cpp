/*
 * Fichier : FeuVehicule.cpp
 * Auteur  : [TON NOM]
 */
#include "FeuVehicule.h"

FeuVehicule::FeuVehicule(uint8_t pinRouge, uint8_t pinJaune, uint8_t pinVert,
                         uint8_t pinFleche)
    : _pinRouge(pinRouge), _pinJaune(pinJaune), _pinVert(pinVert),
      _pinFleche(pinFleche), _etat(EtatFeu::ETEINT) {}

void FeuVehicule::begin() {
  pinMode(_pinRouge, OUTPUT);
  pinMode(_pinJaune, OUTPUT);
  pinMode(_pinVert, OUTPUT);
  if (_pinFleche != PIN_AUCUNE) {
    pinMode(_pinFleche, OUTPUT);
  }
  setEtat(EtatFeu::ETEINT);
}

void FeuVehicule::setEtat(EtatFeu etat) {
  _etat = etat;
  switch (etat) {
    case EtatFeu::ROUGE:         ecrire(true,  false, false, false); break;
    case EtatFeu::JAUNE:         ecrire(false, true,  false, false); break;
    case EtatFeu::VERT:          ecrire(false, false, true,  false); break;
    case EtatFeu::ROUGE_FLECHE:  ecrire(false, false, false, true);  break;
    case EtatFeu::ETEINT:
    default:                     ecrire(false, false, false, false); break;
  }
}

EtatFeu FeuVehicule::getEtat() const {
  return _etat;
}

void FeuVehicule::ecrire(bool rouge, bool jaune, bool vert, bool fleche) {
  digitalWrite(_pinRouge, rouge);
  digitalWrite(_pinJaune, jaune);
  digitalWrite(_pinVert, vert);
  if (_pinFleche != PIN_AUCUNE) {
    digitalWrite(_pinFleche, fleche);
  }
}