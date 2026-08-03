// ============================================================================
//  Celikkubbe_Firmware.ino  -  ANA DOSYA
//  Raspberry Pi Pico 2 (RP2350) gomulu yazilimi
//  Teknofest Celikkubbe Hava Savunma Sistemi
//
//  GOREV: Jetson'dan (UART/seri) motor ve lazer komutlarini al, iki eksenli
//  step motorlari sur, guvenligi (200 ms watchdog + acil stop + yasak bolge)
//  sagla, lazeri kontrollu tetikle ve durum geri bildirimi gonder.
//
//  Derleme: Arduino IDE + "Raspberry Pi Pico/RP2040/RP2350" (Earle Philhower)
//  Kart: Raspberry Pi Pico 2
//  Gerekli kutuphane: AccelStepper (Kutuphane Yoneticisi'nden yukleyin)
//  Ayrintili kurulum icin README.md'ye bakin.
// ============================================================================
#include "config.h"
#include "Motor.h"
#include "Encoder.h"
#include "Laser.h"
#include "Safety.h"
#include "Comms.h"

static SysState state       = ST_BOOT;
static SysMode  currentMode = MODE_MANUAL;   // gelen komuta gore guncellenir
static unsigned long lastFeedback = 0;
static unsigned long lastLed      = 0;

// ---------------------------------------------------------------------------
void setup() {
  pinMode(PIN_STATUS_LED, OUTPUT);
  digitalWrite(PIN_STATUS_LED, HIGH);

  Comms.begin();       // Serial baslatir
  Laser.begin();       // ILK IS: lazeri guvenli (kapali) duruma getir
  Motors.begin();
  Encoders.begin();
  Safety.begin();

#if HW_WATCHDOG_USED
  // Donanimsal watchdog: firmware kilitlenir ve wdt_reset cagrilmazsa
  // Pico kendini yeniden baslatir.
  rp2040.wdt_begin(HW_WATCHDOG_MS);
#endif

  // Acilista referans konuma git (homing) ve enkoderleri sifirla
  Motors.doHoming();
  Encoders.zero();

  state = ST_IDLE;
  digitalWrite(PIN_STATUS_LED, LOW);
}

// ---------------------------------------------------------------------------
void loop() {
#if HW_WATCHDOG_USED
  rp2040.wdt_reset();               // donanim watchdog'u besle
#endif

  // 1) HABERLESME ---------------------------------------------------------
  if (Comms.poll()) {
    Safety.feed();                  // gecerli mesaj -> yazilim watchdog beslendi
  }
  if (Comms.hasMotorCmd()) {
    MotorCmd mc = Comms.motorCmd();
    currentMode = (mc.mode == MODE_AUTO) ? MODE_AUTO : MODE_MANUAL;
    Motors.setTargetSteps(mc.steps_x, mc.steps_y);   // guvenlik sinirlari iceride
  }
  if (Comms.hasLaserCmd()) {
    LaserCmd lc = Comms.laserCmd();
    Laser.command(lc.permit, lc.power);
  }

  // 2) GUVENLIK DURUMU ----------------------------------------------------
  Safety.update();
  bool emergency = Safety.estopActive() || !Safety.commsAlive();

  // 3) DURUM MAKINESI -----------------------------------------------------
  if (emergency) {
    if (state != ST_EMERGENCY) {
      state = ST_EMERGENCY;
    }
    Laser.forceOff();               // lazeri kes
    Motors.stopAll();               // motorlari yumusakca durdur
  } else {
    if (state == ST_EMERGENCY) {
      // Acil durumdan cikildi -> guvenli sekilde beklemeye don
      state = ST_IDLE;
      Motors.hardHold();
    }
    // Normal calisma: gelen moda gore MANUAL/AUTO
    state = (currentMode == MODE_AUTO) ? ST_AUTO : ST_MANUAL;
  }

  // 4) AKTUATORLERI GUNCELLE ---------------------------------------------
  Motors.run();                     // step uret (non-blocking) - her loop

  // Lazer sadece guvenli VE acil degilken calisabilir
  bool fireOk = !emergency && Safety.fireAllowed(Motors.panDeg());
  Laser.update(fireOk);
  Safety.setLaserTimeout(Laser.burstTimedOut());

  // 5) GERI BILDIRIM (/pico/feedback) ------------------------------------
  unsigned long now = millis();
  if (now - lastFeedback >= (1000UL / FEEDBACK_RATE_HZ)) {
    lastFeedback = now;
    int current_mA = 0;             // TODO: akim sensoru varsa buraya oku
    Comms.sendFeedback(Motors.panSteps(), Motors.tiltSteps(),
                       current_mA, (uint8_t)Safety.error(), (uint8_t)state);
  }

  // 6) DURUM LED'i --------------------------------------------------------
  //    EMERGENCY: hizli yanip sonme, AUTO: yavas, MANUAL: sabik, IDLE: kapali
  updateStatusLed(now);
}

// ---------------------------------------------------------------------------
void updateStatusLed(unsigned long now) {
  int period = 0;                   // 0 = sabit
  switch (state) {
    case ST_EMERGENCY: period = 100;  break;   // hizli flash
    case ST_AUTO:      period = 500;  break;   // yavas flash
    case ST_MANUAL:    digitalWrite(PIN_STATUS_LED, HIGH); return;  // sabit yanik
    default:           digitalWrite(PIN_STATUS_LED, LOW);  return;  // IDLE kapali
  }
  if (now - lastLed >= (unsigned long)period) {
    lastLed = now;
    digitalWrite(PIN_STATUS_LED, !digitalRead(PIN_STATUS_LED));
  }
}
