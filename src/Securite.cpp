// Auteur : a confirmer par l'equipe.
#include "Securite.h"
#include "pins.h"

SemaphoreHandle_t Securite::signalConflit = nullptr;

bool Securite::begin() {
  pinMode(PIN_CONFLIT, INPUT_PULLUP);
  pinMode(PIN_URGENCE, INPUT_PULLUP);
  pinMode(PIN_RESET_SECURITE, INPUT_PULLUP);
  dernierReset = resetStable = digitalRead(PIN_RESET_SECURITE) == LOW;
  depuisReset = millis();
  signalConflit = xSemaphoreCreateBinary();
  if (!signalConflit) return false;
  attachInterrupt(digitalPinToInterrupt(PIN_CONFLIT), interruptionConflit, FALLING);
  return true;
}

void IRAM_ATTR Securite::interruptionConflit() {
  BaseType_t reveil = pdFALSE;
  xSemaphoreGiveFromISR(signalConflit, &reveil);
  if (reveil == pdTRUE) portYIELD_FROM_ISR();
}

bool Securite::attendreConflit(TickType_t attente) {
  return xSemaphoreTake(signalConflit, attente) == pdTRUE;
}
bool Securite::conflitActif() const { return digitalRead(PIN_CONFLIT) == LOW; }
bool Securite::urgenceActive() const { return digitalRead(PIN_URGENCE) == LOW; }

bool Securite::resetAppuye(uint32_t maintenant) {
  bool brut = digitalRead(PIN_RESET_SECURITE) == LOW;
  if (brut != dernierReset) { dernierReset = brut; depuisReset = maintenant; }
  if (brut != resetStable && maintenant - depuisReset >= 40) {
    resetStable = brut;
    return resetStable; // un seul evenement par appui
  }
  return false;
}
