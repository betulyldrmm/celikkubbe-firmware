// ============================================================================
//  Encoder.h  -  Quadrature enkoder okuma (kapali cevrim geri besleme)
//  Enkoder A/B sinyalleri 5V ise Pico'ya BSS138 seviye donusturucu ile baglanir.
//  ENCODER_USED=false ise bu modul pasiftir (surucu kapali cevrimi kendi yapar).
// ============================================================================
#ifndef ENCODER_H
#define ENCODER_H

#include "config.h"

class EncoderReader {
public:
  void begin();
  long panCount();          // ham enkoder sayimi
  long tiltCount();
  float panDeg();           // enkoderden okunan gercek aci
  float tiltDeg();
  void  zero();             // sayimlari sifirla (homing sonrasi)
};

extern EncoderReader Encoders;

#endif // ENCODER_H
