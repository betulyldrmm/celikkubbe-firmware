// ============================================================================
//  Laser.h  -  Lazer kontrolu (P-DA-01 surucusune PWM)
//  !!! DIKKAT: 80W lazer ciddi goz/yanik tehlikesidir. !!!
//  - Varsayilan durum HER ZAMAN kapali.
//  - Sadece update(fireAllowed=true) verildiginde ve izin geldiginde yanar.
//  - Tek atis LASER_MAX_BURST_MS ile sinirlidir; asilirsa otomatik kesilir.
// ============================================================================
#ifndef LASER_H
#define LASER_H

#include "config.h"

class LaserControl {
public:
  void begin();
  void command(bool permit, uint8_t power);  // /engagement/laser_cmd'den gelir
  void update(bool fireAllowed);             // HER loop; guvenlik kapisi
  void forceOff();                           // acil kapatma
  bool isFiring();
  bool burstTimedOut();                      // atis suresi asildi mi (hata kodu)

private:
  bool     _permit  = false;   // Jetson izni
  uint8_t  _power   = 0;       // istenen guc 0..255
  bool     _firing  = false;
  bool     _lockout = false;   // sure asimi kilidi
  unsigned long _burstStart = 0;
  void writePwm(uint8_t p);
};

extern LaserControl Laser;

#endif // LASER_H
