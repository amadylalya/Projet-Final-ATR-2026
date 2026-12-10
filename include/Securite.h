#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

// Entrees supplementaires de la maquette. Aucun acces aux feux dans l'ISR.
// Auteur de cette partie : a confirmer par l'equipe.
class Securite {
public:
  bool begin();
  bool attendreConflit(TickType_t attente);
  bool conflitActif() const;
  bool urgenceActive() const;
  bool resetAppuye(uint32_t maintenant);
private:
  static SemaphoreHandle_t signalConflit;
  static void IRAM_ATTR interruptionConflit();
  bool dernierReset = false;
  bool resetStable = false;
  uint32_t depuisReset = 0;
};
