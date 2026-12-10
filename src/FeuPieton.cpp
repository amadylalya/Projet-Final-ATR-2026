/*
 * Fichier : FeuPieton.cpp
 */
#include "FeuPieton.h"

FeuPieton::FeuPieton(uint8_t pin)
    : _pin(pin), _etat(EtatPieton::ARRET), _vertAllume(false) {}

void FeuPieton::begin() {
  pinMode(_pin, OUTPUT);
  digitalWrite(_pin, LOW);
  _etat = EtatPieton::ARRET;
  _vertAllume = false;
}

void FeuPieton::setEtat(EtatPieton etat) {
  // Le vert ne peut clignoter que s'il etait deja allume (fin de traversee).
  // Sinon (ex. phase sautee) le pieton resterait au rouge.
  if (etat == EtatPieton::CLIGNOTE && _etat == EtatPieton::ARRET) {
    etat = EtatPieton::ARRET;
  }
  _etat = etat;

  switch (etat) {
    case EtatPieton::MARCHE:
      _vertAllume = true;
      digitalWrite(_pin, HIGH);
      break;

    case EtatPieton::CLIGNOTE:
      // reste allume jusqu'au prochain actualiser()
      break;

    case EtatPieton::ARRET:
    default:
      _vertAllume = false;
      digitalWrite(_pin, LOW);
      break;
  }
}

EtatPieton FeuPieton::getEtat() const {
  return _etat;
}

void FeuPieton::actualiser() {
  if (_etat == EtatPieton::CLIGNOTE) {
    _vertAllume = !_vertAllume;
    digitalWrite(_pin, _vertAllume ? HIGH : LOW);
  }
}