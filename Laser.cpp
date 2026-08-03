// ============================================================================
//  Laser.cpp  -  Lazer kontrol modulu uygulamasi
// ============================================================================
#include "Laser.h"

LaserControl Laser;  // global tekil nesne

void LaserControl::writePwm(uint8_t p) {
  analogWrite(PIN_LASER_PWM, p);
}

void LaserControl::begin() {
  pinMode(PIN_LASER_PWM, OUTPUT);
  // PWM frekans/cozunurluk (Arduino-Pico)
  analogWriteFreq(LASER_PWM_FREQ_HZ);
  analogWriteRange(LASER_PWM_RANGE);
  writePwm(0);            // BASLANGIC: KAPALI (guvenli varsayilan)
  _permit = false; _power = 0; _firing = false; _lockout = false;
}

void LaserControl::command(bool permit, uint8_t power) {
  _permit = permit;
  _power  = (power > LASER_MAX_POWER) ? LASER_MAX_POWER : power;
  // Izin geri cekildiyse sure-asimi kilidini kaldir (yeniden atisa hazir)
  if (!permit) _lockout = false;
}

void LaserControl::update(bool fireAllowed) {
  // Ates edilebilir mi? Tum kosullar dogru olmali.
  bool wantFire = fireAllowed && _permit && !_lockout && _power > 0;

  if (wantFire) {
    if (!_firing) {                 // yeni atis basladi
      _firing = true;
      _burstStart = millis();
    }
    // Sure asimi kontrolu
    if (millis() - _burstStart > LASER_MAX_BURST_MS) {
      _lockout = true;              // guvenlik: bu atisi kes
      _firing = false;
      writePwm(0);
      return;
    }
    writePwm(_power);
  } else {
    _firing = false;
    writePwm(0);
  }
}

void LaserControl::forceOff() {
  _firing = false;
  writePwm(0);
}

bool LaserControl::isFiring()      { return _firing; }
bool LaserControl::burstTimedOut() { return _lockout; }
