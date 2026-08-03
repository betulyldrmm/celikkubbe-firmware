// ============================================================================
//  Motor.h  -  Iki eksenli step motor kontrolu (STEP/DIR)
//  AccelStepper kutuphanesini kullanir (ivmelenme/yavaslama otomatik).
//  Tum guvenlik sinirlarini (tilt min/max, yasak bolge) burada uygular.
// ============================================================================
#ifndef MOTOR_H
#define MOTOR_H

#include "config.h"

class MotorControl {
public:
  void begin();
  void enable(bool on);          // motor surucu enable hatti (varsa)
  void run();                    // HER loop() cagrilmali (adim uretir)

  // Hedef konum komutlari (guvenlik sinirlari otomatik uygulanir)
  void setTargetSteps(long panSteps, long tiltSteps);  // mutlak hedef (adim)
  void setTargetDeg(float panDeg, float tiltDeg);      // mutlak hedef (derece)

  void stopAll();                // yumusak dur (ivme ile)
  void hardHold();               // oldugu yerde kilitle (hedef = guncel konum)
  bool doHoming();               // acilista referans konuma git

  // Durum sorgulari
  float panDeg();
  float tiltDeg();
  long  panSteps();
  long  tiltSteps();
  bool  limitHit();              // son komutta sinira dayanildi mi

private:
  long  degToPanSteps(float deg);
  long  degToTiltSteps(float deg);
  float panStepsToDeg(long s);
  float tiltStepsToDeg(long s);
  bool  panInNoGo(float deg);    // hareketE yasak bolge kontrolu
  bool  _limit = false;
};

extern MotorControl Motors;

#endif // MOTOR_H
