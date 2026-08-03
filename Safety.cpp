// ============================================================================
//  Safety.cpp  -  Guvenlik yoneticisi uygulamasi
// ============================================================================
#include "Safety.h"

SafetyManager Safety;  // global tekil nesne

void SafetyManager::begin() {
#if ESTOP_ACTIVE_LOW
  pinMode(PIN_ESTOP, INPUT_PULLUP);   // NC kontak: normalde HIGH, basilinca LOW
#else
  pinMode(PIN_ESTOP, INPUT);
#endif
  _lastMsg = millis();
  _laserTimeout = false;
}

void SafetyManager::feed() {
  _lastMsg = millis();
}

void SafetyManager::update() {
  // Su an icin ek is yok; commsAlive() ve estopActive() anlik hesaplaniyor.
}

bool SafetyManager::commsAlive() {
  return (millis() - _lastMsg) <= WATCHDOG_TIMEOUT_MS;
}

bool SafetyManager::estopActive() {
  int v = digitalRead(PIN_ESTOP);
#if ESTOP_ACTIVE_LOW
  return (v == LOW);
#else
  return (v == HIGH);
#endif
}

bool SafetyManager::panInNoGoFire(float deg) {
#if NOGO_FIRE_COUNT > 0
  for (int i = 0; i < NOGO_FIRE_COUNT; i++) {
    if (deg >= NOGO_FIRE_PAN[i][0] && deg <= NOGO_FIRE_PAN[i][1]) return true;
  }
#endif
  return false;
}

bool SafetyManager::moveAllowed(float panDeg) {
  if (estopActive()) return false;
  return true;   // hareketE yasak bolge kontrolu Motor modulunde uygulaniyor
}

bool SafetyManager::fireAllowed(float panDeg) {
  if (estopActive())       return false;   // acil stop
  if (!commsAlive())       return false;   // watchdog: haberlesme koptu
  if (panInNoGoFire(panDeg)) return false; // atisa yasak bolge
  return true;
}

void SafetyManager::setLaserTimeout(bool on) { _laserTimeout = on; }

ErrorCode SafetyManager::error() {
  // Oncelik sirasi: estop > watchdog > lazer timeout > yok
  if (estopActive())   return ERR_ESTOP;
  if (!commsAlive())   return ERR_WATCHDOG;
  if (_laserTimeout)   return ERR_LASER_TIMEOUT;
  return ERR_NONE;
}
