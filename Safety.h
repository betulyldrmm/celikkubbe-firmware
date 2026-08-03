// ============================================================================
//  Safety.h  -  Guvenlik yoneticisi
//  - Watchdog (200 ms haberlesme kaybi -> guvenli mod)  [KTR gereksinimi]
//  - Acil stop butonu okuma
//  - Atisa yasak bolge kontrolu
//  - Aktif hata kodu
// ============================================================================
#ifndef SAFETY_H
#define SAFETY_H

#include "config.h"

class SafetyManager {
public:
  void begin();
  void feed();                       // gecerli mesaj/heartbeat geldi -> watchdog besle
  void update();                     // HER loop: durumu tazele

  bool commsAlive();                 // watchdog suresi icinde mesaj geldi mi
  bool estopActive();                // acil stop basili mi
  bool moveAllowed(float panDeg);    // harekete izin (yasak bolge disi)
  bool fireAllowed(float panDeg);    // atisa izin: watchdog+estop+yasak bolge

  ErrorCode error();                 // en oncelikli aktif hata
  void setLaserTimeout(bool on);     // Laser modulu sure asiminda bunu set eder

private:
  volatile unsigned long _lastMsg = 0;
  bool _laserTimeout = false;
  bool panInNoGoFire(float deg);
};

extern SafetyManager Safety;

#endif // SAFETY_H
