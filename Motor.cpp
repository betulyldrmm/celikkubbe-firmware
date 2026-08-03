// ============================================================================
//  Motor.cpp  -  Motor kontrol modulu uygulamasi
// ============================================================================
#include "Motor.h"
#include <AccelStepper.h>

// Iki motor: DRIVER modu = STEP + DIR pini ile calisir
static AccelStepper panStepper (AccelStepper::DRIVER, PIN_PAN_STEP,  PIN_PAN_DIR);
static AccelStepper tiltStepper(AccelStepper::DRIVER, PIN_TILT_STEP, PIN_TILT_DIR);

MotorControl Motors;  // global tekil nesne

// ---- Derece <-> adim donusumleri (yon isareti dahil) ----
long MotorControl::degToPanSteps(float deg) {
  return (long)(deg * PAN_STEPS_PER_DEG * PAN_DIR_SIGN);
}
long MotorControl::degToTiltSteps(float deg) {
  return (long)(deg * TILT_STEPS_PER_DEG * TILT_DIR_SIGN);
}
float MotorControl::panStepsToDeg(long s) {
  return (float)s / (PAN_STEPS_PER_DEG * PAN_DIR_SIGN);
}
float MotorControl::tiltStepsToDeg(long s) {
  return (float)s / (TILT_STEPS_PER_DEG * TILT_DIR_SIGN);
}

// ---- Harekete yasak bolge kontrolu (pan derece) ----
bool MotorControl::panInNoGo(float deg) {
#if NOGO_MOVE_COUNT > 0
  for (int i = 0; i < NOGO_MOVE_COUNT; i++) {
    if (deg >= NOGO_MOVE_PAN[i][0] && deg <= NOGO_MOVE_PAN[i][1]) return true;
  }
#endif
  return false;
}

void MotorControl::begin() {
  panStepper.setMaxSpeed(MOTOR_MAX_SPEED);
  panStepper.setAcceleration(MOTOR_ACCEL);
  tiltStepper.setMaxSpeed(MOTOR_MAX_SPEED);
  tiltStepper.setAcceleration(MOTOR_ACCEL);

#if MOTOR_ENABLE_USED
  pinMode(PIN_MOTOR_ENABLE, OUTPUT);
  enable(true);
#endif
}

void MotorControl::enable(bool on) {
#if MOTOR_ENABLE_USED
  // Cogu surucude ENABLE aktif-dusuk (LOW = enerjili)
  digitalWrite(PIN_MOTOR_ENABLE, on ? LOW : HIGH);
#else
  (void)on;
#endif
}

void MotorControl::run() {
  panStepper.run();
  tiltStepper.run();
}

void MotorControl::setTargetSteps(long panT, long tiltT) {
  _limit = false;

  // --- TILT: min/max derece sinirina kis ---
  float tiltDegT = tiltStepsToDeg(tiltT);
  if (tiltDegT < TILT_MIN_DEG) { tiltDegT = TILT_MIN_DEG; _limit = true; }
  if (tiltDegT > TILT_MAX_DEG) { tiltDegT = TILT_MAX_DEG; _limit = true; }
  tiltT = degToTiltSteps(tiltDegT);

  // --- PAN: surekli degilse min/max, ayrica yasak bolge ---
  float panDegT = panStepsToDeg(panT);
#if !PAN_CONTINUOUS
  if (panDegT < PAN_MIN_DEG) { panDegT = PAN_MIN_DEG; _limit = true; }
  if (panDegT > PAN_MAX_DEG) { panDegT = PAN_MAX_DEG; _limit = true; }
#endif
  if (panInNoGo(panDegT)) {
    // Yasak bolgeye girme -> pan hedefini guncel konumda tut
    panT = panStepper.currentPosition();
    _limit = true;
  } else {
    panT = degToPanSteps(panDegT);
  }

  panStepper.moveTo(panT);
  tiltStepper.moveTo(tiltT);
}

void MotorControl::setTargetDeg(float panDegT, float tiltDegT) {
  setTargetSteps(degToPanSteps(panDegT), degToTiltSteps(tiltDegT));
}

void MotorControl::stopAll() {
  panStepper.stop();    // ivme ile yumusak dur
  tiltStepper.stop();
}

void MotorControl::hardHold() {
  // Bulundugu adimda kilitle: hedefi guncel konuma esitle
  panStepper.moveTo(panStepper.currentPosition());
  tiltStepper.moveTo(tiltStepper.currentPosition());
}

bool MotorControl::doHoming() {
  // BASIT homing: limit switch varsa ona kadar yavas git, yoksa
  // bulundugu konumu sifir kabul et.
#if HOMING_SWITCH_USED
  pinMode(PIN_PAN_HOME,  INPUT_PULLUP);
  pinMode(PIN_TILT_HOME, INPUT_PULLUP);
  // Tilt'i asagi dogru yavasca surerek switch'e degene kadar git
  tiltStepper.setMaxSpeed(MOTOR_MAX_SPEED * 0.15f);
  tiltStepper.move(degToTiltSteps(-200.0f));   // asagi yonde bol adim
  unsigned long t0 = millis();
  while (digitalRead(PIN_TILT_HOME) == HIGH && millis() - t0 < 8000) {
    tiltStepper.run();
  }
  tiltStepper.stop();
  tiltStepper.setCurrentPosition(0);
  // Pan icin benzer sekilde yapilabilir (slip ring'de opsiyonel)
  tiltStepper.setMaxSpeed(MOTOR_MAX_SPEED);
  panStepper.setCurrentPosition(0);
  return true;
#else
  // Switch yok: mevcut konumu sifir referans al
  panStepper.setCurrentPosition(0);
  tiltStepper.setCurrentPosition(0);
  return true;
#endif
}

float MotorControl::panDeg()   { return panStepsToDeg(panStepper.currentPosition()); }
float MotorControl::tiltDeg()  { return tiltStepsToDeg(tiltStepper.currentPosition()); }
long  MotorControl::panSteps() { return panStepper.currentPosition(); }
long  MotorControl::tiltSteps(){ return tiltStepper.currentPosition(); }
bool  MotorControl::limitHit() { return _limit; }
