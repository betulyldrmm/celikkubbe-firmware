// ============================================================================
//  Encoder.cpp  -  Quadrature enkoder okuma (interrupt tabanli)
// ============================================================================
#include "Encoder.h"

EncoderReader Encoders;  // global tekil nesne

#if ENCODER_USED

// Interrupt'lar dosya-kapsamli degiskenler uzerinde calisir (ISR gerekliligi)
static volatile long panCnt  = 0;
static volatile long tiltCnt = 0;

// Onceki durumları saklayarak yon tespiti (basit x2 decode: A kenarinda B'ye bak)
static inline void panISR() {
  // A pininde degisim oldu: B'nin durumu yonu verir
  bool a = digitalRead(PIN_PAN_ENC_A);
  bool b = digitalRead(PIN_PAN_ENC_B);
  if (a == b) panCnt++; else panCnt--;
}
static inline void tiltISR() {
  bool a = digitalRead(PIN_TILT_ENC_A);
  bool b = digitalRead(PIN_TILT_ENC_B);
  if (a == b) tiltCnt++; else tiltCnt--;
}

void EncoderReader::begin() {
  pinMode(PIN_PAN_ENC_A,  INPUT);
  pinMode(PIN_PAN_ENC_B,  INPUT);
  pinMode(PIN_TILT_ENC_A, INPUT);
  pinMode(PIN_TILT_ENC_B, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_PAN_ENC_A),  panISR,  CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_TILT_ENC_A), tiltISR, CHANGE);
}

long EncoderReader::panCount() {
  noInterrupts(); long v = panCnt; interrupts(); return v;
}
long EncoderReader::tiltCount() {
  noInterrupts(); long v = tiltCnt; interrupts(); return v;
}
void EncoderReader::zero() {
  noInterrupts(); panCnt = 0; tiltCnt = 0; interrupts();
}
float EncoderReader::panDeg()  { return (float)panCount()  / ENC_COUNTS_PER_DEG_PAN;  }
float EncoderReader::tiltDeg() { return (float)tiltCount() / ENC_COUNTS_PER_DEG_TILT; }

#else  // ENCODER_USED == false : modul pasif

void  EncoderReader::begin()     {}
long  EncoderReader::panCount()  { return 0; }
long  EncoderReader::tiltCount() { return 0; }
void  EncoderReader::zero()      {}
float EncoderReader::panDeg()    { return 0.0f; }
float EncoderReader::tiltDeg()   { return 0.0f; }

#endif
