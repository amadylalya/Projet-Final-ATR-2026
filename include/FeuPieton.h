
#pragma once
#include <Arduino.h>
#include "types.h"

class FeuPieton {
 public:
  FeuPieton(uint8_t pin);

  void begin();
  void setEtat(EtatPieton etat);
  EtatPieton getEtat() const;
  void actualiser();
  bool vertAllume() const { return _vertAllume; } // lecture seule pour le Web

 private:
  uint8_t _pin;

  EtatPieton _etat;
  bool _vertAllume;
};
