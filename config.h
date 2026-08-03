// ============================================================================
//  config.h  -  Celikkubbe Hava Savunma Sistemi / Pico 2 Firmware
//  Tum pin tanimlari, sinirlar ve sabitler burada. TEK degistirilecek dosya bu.
//  Donaniminizi kurduktan sonra buradaki pin numaralarini ve sinirlari
//  kendi baglantilariniza gore guncelleyin.
// ============================================================================
#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ----------------------------------------------------------------------------
//  1) PIN HARITASI  (Raspberry Pi Pico 2 - GPIO numaralari)
//  NOT: Bu numaralar ornektir. Gercek lehimlemenize gore degistirin.
// ----------------------------------------------------------------------------

// --- PAN ekseni (X / azimut) step motor: STEP + DIR ---
#define PIN_PAN_STEP     2
#define PIN_PAN_DIR      3
// --- PAN enkoder (kapali cevrim geri besleme). 5V -> BSS138 -> 3.3V ---
#define PIN_PAN_ENC_A    6
#define PIN_PAN_ENC_B    7

// --- TILT ekseni (Y / yukselis) step motor: STEP + DIR ---
#define PIN_TILT_STEP    4
#define PIN_TILT_DIR     5
// --- TILT enkoder ---
#define PIN_TILT_ENC_A   8
#define PIN_TILT_ENC_B   9

// Enkoderi Pico'dan dogrudan okuyacak misiniz?
// NOT: Entegre surucu bazi step motorlarda kapali cevrimi surucu KENDI ICINDE
// yapar ve disariya sadece STEP/DIR + alarm verir. O durumda ENCODER_USED=false
// birakin (Pico enkoder okumaz, komut edilen konumu esas alir).
// A/B enkoder cikisi Pico'ya geliyorsa true yapin.
#define ENCODER_USED     true
#define ENC_COUNTS_PER_DEG_PAN   16.0f   // enkoderin 1 derecede urettigi sayim (PPR'ye gore)
#define ENC_COUNTS_PER_DEG_TILT  16.0f

// --- LAZER (P-DA-01 surucusune PWM). Pico 3.3V lojik dogrudan calisir ---
#define PIN_LASER_PWM    10

// --- ACIL STOP buton sinyali (donanimsal kesici AC girist; bu sadece
//     yazilimsal ek okuma icin). NC kontak -> normalde HIGH, basilinca LOW ---
#define PIN_ESTOP        11

// --- Motor surucu ENABLE hatti (opsiyonel; surucude varsa) ---
#define PIN_MOTOR_ENABLE 12          // LOW = motorlar enerjili (surucuye gore)
#define MOTOR_ENABLE_USED false      // Surucude enable hatti yoksa false birakin

// --- (Opsiyonel) Homing icin limit switch'ler. Yoksa USED = false ---
#define PIN_PAN_HOME     14
#define PIN_TILT_HOME    15
#define HOMING_SWITCH_USED false     // Limit switch yoksa false (enkoder sifiri kullanilir)

// --- Durum LED'i (Pico uzerindeki dahili LED) ---
#define PIN_STATUS_LED   LED_BUILTIN

// ----------------------------------------------------------------------------
//  2) MOTOR / MEKANIK PARAMETRELER
//  STEPS_PER_DEG: 1 derece donmek icin gereken (mikro)adim sayisi.
//  Hesap: (motor tam tur adimi * mikroadim * disli orani) / 360
//  Ornek: 200 adim/tur * 8 mikroadim * 1 (dogrudan) = 1600 adim/tur -> /360 = 4.444
//  KENDI sisteminizin disli oranina gore MUTLAKA guncelleyin.
// ----------------------------------------------------------------------------
#define PAN_STEPS_PER_DEG    4.4444f
#define TILT_STEPS_PER_DEG   4.4444f

// Hiz ve ivme (adim/sn ve adim/sn^2). Motor 200kHz'e kadar destekliyor ama
// mekanik yuke gore guvenli baslayin, sonra artirin.
#define MOTOR_MAX_SPEED      8000.0f    // adim/sn
#define MOTOR_ACCEL          6000.0f    // adim/sn^2

// Yon isareti: motor ters donuyorsa -1 yapin.
#define PAN_DIR_SIGN         (+1)
#define TILT_DIR_SIGN        (+1)

// ----------------------------------------------------------------------------
//  3) EKSEN SINIRLARI ve YASAK BOLGELER (guvenlik)
//  Aci cinsinden tanimlayin; kod adime cevirir.
//  PAN: slip ring sayesinde 360 surekli doner -> fiziksel limit YOK.
//  TILT: fiziksel limitleri vardir -> min/max zorunlu.
// ----------------------------------------------------------------------------
#define PAN_CONTINUOUS       true       // PAN sinirsiz mi (slip ring)? true
#define PAN_MIN_DEG          (-180.0f)  // PAN_CONTINUOUS=true ise kullanilmaz
#define PAN_MAX_DEG          ( 180.0f)

#define TILT_MIN_DEG         (-10.0f)   // namlu asagi limiti
#define TILT_MAX_DEG         ( 85.0f)   // namlu yukari limiti

// --- HAREKETE YASAK ALAN (pan acisi bu araliklara giremez) ---
//     Ornek: kendi ekibinize dogru olan aralik.
//     Kullanmak istemiyorsaniz COUNT = 0 yapin.
#define NOGO_MOVE_COUNT      0
static const float NOGO_MOVE_PAN[][2] = {
  // { min_deg, max_deg }
  { 170.0f, 190.0f },
};

// --- ATISA YASAK ALAN (bu pan araliklarinda lazer ATES ETMEZ) ---
//     Ornek: izleyicilere / tehlikeli yone dogru.
#define NOGO_FIRE_COUNT      0
static const float NOGO_FIRE_PAN[][2] = {
  { -30.0f, 30.0f },
};

// ----------------------------------------------------------------------------
//  4) LAZER PARAMETRELERI  (DIKKAT: 80W lazer - ciddi tehlike)
// ----------------------------------------------------------------------------
#define LASER_PWM_FREQ_HZ    5000       // P-DA-01 icin PWM frekansi (Hz)
#define LASER_PWM_RANGE      255        // PWM cozunurlugu (0..255)
#define LASER_MAX_POWER      255        // izin verilen en yuksek guc
// Tek bir atisin en fazla ne kadar surebilecegi (ms). Bu sure sonunda
// lazer OTOMATIK kapanir; "takili kalan lazer" senaryosunu imkansiz kilar.
#define LASER_MAX_BURST_MS   1500

// ----------------------------------------------------------------------------
//  5) GUVENLIK / WATCHDOG
// ----------------------------------------------------------------------------
// KTR gereksinimi: 200 ms icinde komut/heartbeat gelmezse guvenli moda gec.
#define WATCHDOG_TIMEOUT_MS  200
// Donanimsal watchdog (firmware kilitlenirse Pico kendini resetler).
#define HW_WATCHDOG_MS       500
#define HW_WATCHDOG_USED     true
// ESTOP butonu aktif seviye: NC kontak -> basilinca LOW.
#define ESTOP_ACTIVE_LOW     true

// ----------------------------------------------------------------------------
//  6) HABERLESME  (Jetson <-> Pico, UART/USB seri)
//  Mikro-ROS'a gecince sadece Comms modulu degisir; geri kalan ayni kalir.
// ----------------------------------------------------------------------------
#define SERIAL_BAUD          921600     // yuksek hiz; Jetson tarafiyla ayni olmali
#define FEEDBACK_RATE_HZ     50         // /pico/feedback yayin sikligi
#define USE_CHECKSUM         true       // mesaj sonunda XOR saglama kullan

// Komut/durum donus kodlari (feedback hata kodu alani)
enum ErrorCode {
  ERR_NONE          = 0,
  ERR_WATCHDOG      = 1,   // haberlesme koptu
  ERR_ESTOP         = 2,   // acil stop basili
  ERR_LIMIT         = 3,   // eksen sinira dayandi
  ERR_BAD_MSG       = 4,   // bozuk mesaj alindi
  ERR_LASER_TIMEOUT = 5    // atis suresi asildi, lazer kesildi
};

// Sistem modlari (MotorCmd.mode alanindan gelir)
enum SysMode {
  MODE_MANUAL = 0,   // kullanici arayuzunden elle kontrol (Asama-1)
  MODE_AUTO   = 1    // otonom (Asama-2/3)
};

// Ana durum makinesi durumlari
enum SysState {
  ST_BOOT = 0,       // acilis + homing
  ST_IDLE,           // bekleme
  ST_MANUAL,         // manuel kontrol
  ST_AUTO,           // otonom takip
  ST_EMERGENCY       // acil / guvenli mod
};

#endif // CONFIG_H
