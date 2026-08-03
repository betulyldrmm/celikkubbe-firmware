// ============================================================================
//  Comms.cpp  -  Haberlesme modulu uygulamasi
// ============================================================================
#include "Comms.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

CommsManager Comms;  // global tekil nesne

void CommsManager::begin() {
  Serial.begin(SERIAL_BAUD);
  _len = 0; _mcFresh = false; _lcFresh = false; _bad = false;
}

uint8_t CommsManager::xorChecksum(const char* s, int n) {
  uint8_t c = 0;
  for (int i = 0; i < n; i++) c ^= (uint8_t)s[i];
  return c;
}

// Bir tam satiri isler. Basarili gecerli komutta true doner.
bool CommsManager::processLine(char* line) {
  if (line[0] == '\0') return false;

  // --- Checksum ayikla (varsa) ---
  char* star = strchr(line, '*');
  if (star) {
    *star = '\0';                        // '*' -> string sonu
#if USE_CHECKSUM
    uint8_t given = (uint8_t)strtol(star + 1, nullptr, 16);
    uint8_t calc  = xorChecksum(line, strlen(line));
    if (given != calc) { _bad = true; return false; }   // saglama tutmadi
#endif
  }
#if USE_CHECKSUM
  else {
    // checksum bekleniyordu ama yok -> guvenli tarafta kal, reddet
    _bad = true; return false;
  }
#endif

  // --- Komut tipine gore ayristir ---
  if (line[0] == 'H') {                  // heartbeat
    return true;                         // sadece watchdog beslenir (main'de)
  }
  else if (line[0] == 'M') {             // M,steps_x,steps_y,mode
    char* p = strtok(line + 2, ",");
    if (!p) { _bad = true; return false; }
    long sx = atol(p);
    p = strtok(nullptr, ","); if (!p) { _bad = true; return false; }
    long sy = atol(p);
    p = strtok(nullptr, ","); if (!p) { _bad = true; return false; }
    uint8_t md = (uint8_t)atoi(p);
    _mc.steps_x = sx; _mc.steps_y = sy; _mc.mode = md;
    _mcFresh = true;
    return true;
  }
  else if (line[0] == 'L') {             // L,permit,power
    char* p = strtok(line + 2, ",");
    if (!p) { _bad = true; return false; }
    bool permit = (atoi(p) != 0);
    p = strtok(nullptr, ","); if (!p) { _bad = true; return false; }
    uint8_t pw = (uint8_t)atoi(p);
    _lc.permit = permit; _lc.power = pw;
    _lcFresh = true;
    return true;
  }

  _bad = true;
  return false;                          // bilinmeyen komut
}

bool CommsManager::poll() {
  bool anyValid = false;
  _bad = false;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      _buf[_len] = '\0';
      if (processLine(_buf)) anyValid = true;
      _len = 0;
    } else {
      if (_len < BUFSZ - 1) _buf[_len++] = c;
      else _len = 0;                     // tasma: satiri at
    }
  }
  return anyValid;
}

bool CommsManager::hasMotorCmd() { bool f = _mcFresh; _mcFresh = false; return f; }
bool CommsManager::hasLaserCmd() { bool f = _lcFresh; _lcFresh = false; return f; }
MotorCmd CommsManager::motorCmd() { return _mc; }
LaserCmd CommsManager::laserCmd() { return _lc; }
bool CommsManager::lastMsgBad()  { return _bad; }

void CommsManager::sendFeedback(long panSteps, long tiltSteps,
                                int current_mA, uint8_t err, uint8_t state) {
  char body[80];
  int n = snprintf(body, sizeof(body), "F,%ld,%ld,%d,%u,%u",
                   panSteps, tiltSteps, current_mA, err, state);
  if (n <= 0) return;
#if USE_CHECKSUM
  uint8_t cs = xorChecksum(body, n);
  Serial.print(body); Serial.print('*');
  if (cs < 16) Serial.print('0');
  Serial.print(cs, HEX); Serial.print('\n');
#else
  Serial.print(body); Serial.print('\n');
#endif
}
