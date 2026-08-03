// ============================================================================
//  Comms.h  -  Jetson <-> Pico haberlesme (UART/USB seri, ASCII protokol)
//
//  GELEN (Jetson -> Pico):
//    M,<steps_x>,<steps_y>,<mode>*<xor>\n   motor komutu (mutlak hedef adim)
//    L,<permit>,<power>*<xor>\n             lazer komutu (permit:0/1, power:0..255)
//    H*<xor>\n                              heartbeat (sadece watchdog besler)
//  GIDEN (Pico -> Jetson):
//    F,<panSteps>,<tiltSteps>,<current_mA>,<err>,<state>*<xor>\n   feedback
//
//  Mikro-ROS'a gecince SADECE bu dosya degisir:
//    - M/L mesajlari  ->  /engagement/motor_cmd , /engagement/laser_cmd abone
//    - F mesaji       ->  /pico/feedback publish
//  Ana kodun geri kalani (Motor/Laser/Safety/durum makinesi) AYNI kalir.
// ============================================================================
#ifndef COMMS_H
#define COMMS_H

#include "config.h"

struct MotorCmd { long steps_x; long steps_y; uint8_t mode; };
struct LaserCmd { bool permit;  uint8_t power; };

class CommsManager {
public:
  void begin();
  bool poll();               // seri veriyi isle. Gecerli mesaj islendiyse true.

  bool     hasMotorCmd();    // tuketilince temizlenir
  bool     hasLaserCmd();
  MotorCmd motorCmd();
  LaserCmd laserCmd();

  void sendFeedback(long panSteps, long tiltSteps,
                    int current_mA, uint8_t err, uint8_t state);

  bool lastMsgBad();         // son satir bozuk muydu (checksum/format)

private:
  static const int BUFSZ = 96;
  char _buf[BUFSZ];
  int  _len = 0;

  MotorCmd _mc; bool _mcFresh = false;
  LaserCmd _lc; bool _lcFresh = false;
  bool _bad = false;

  bool processLine(char* line);
  uint8_t xorChecksum(const char* s, int n);
};

extern CommsManager Comms;

#endif // COMMS_H
