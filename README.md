# Çelikkubbe – Pico 2 Gömülü Yazılım (Firmware)

Teknofest Çelikkubbe hava savunma sisteminin **gömülü yazılım** tarafı. Raspberry Pi Pico 2 üzerinde çalışır; Jetson'dan gelen motor/lazer komutlarını uygular, güvenliği sağlar, geri bildirim gönderir.

Bu kod **çalışmaya hazır bir iskelet + mantık**tır. Donanımı bağlayınca `config.h` içindeki pin ve sınır değerlerini kendi sisteminize göre güncellemeniz yeterli.

---

## Dosya yapısı

| Dosya | Ne yapar |
|---|---|
| `Celikkubbe_Firmware.ino` | Ana dosya: kurulum + ana döngü + durum makinesi |
| `config.h` | **Tüm ayarlar burada** — pinler, sınırlar, sabitler. İlk bakacağın yer. |
| `Motor.h/.cpp` | İki eksen step motor (STEP/DIR), yumuşak sınırlar, homing |
| `Encoder.h/.cpp` | Enkoder okuma (kapalı çevrim). Kullanmıyorsan `config.h`'de kapat |
| `Laser.h/.cpp` | Lazer PWM kontrolü + atış güvenliği (süre sınırı) |
| `Safety.h/.cpp` | 200 ms watchdog, acil stop, yasak bölge, hata kodu |
| `Comms.h/.cpp` | Jetson ile seri haberleşme (protokol parse + feedback) |
| `mock_jetson.py` | PC'den test için Jetson taklitçisi |

---

## Kurulum (Arduino IDE)

1. **Arduino IDE** kur (2.x).
2. `File > Preferences > Additional Boards Manager URLs` alanına ekle:
   `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`
3. `Tools > Board > Boards Manager` → "Raspberry Pi Pico/RP2040/RP2350" paketini kur.
4. `Tools > Board` → **Raspberry Pi Pico 2** seç.
5. `Tools > Manage Libraries` → **AccelStepper** kütüphanesini kur.
6. Bu klasörün tamamını `Celikkubbe_Firmware` adıyla aç (klasör adı .ino ile aynı olmalı).
7. Pico 2'yi BOOTSEL tuşuna basılı tutarak USB'ye tak → `Upload`.

> PlatformIO kullanacaksanız `platformio.ini`'de `board = pico2`, `framework = arduino`, `lib_deps = waspinator/AccelStepper` yazmanız yeterli.

---

## Bağlantı (varsayılan pinler — `config.h`'den değiştir)

| İşlev | Pico GPIO | Bağlanır |
|---|---|---|
| Pan STEP / DIR | 2 / 3 | Pan motor sürücü |
| Tilt STEP / DIR | 4 / 5 | Tilt motor sürücü |
| Pan enkoder A / B | 6 / 7 | **BSS138 üzerinden** (5V→3.3V) |
| Tilt enkoder A / B | 8 / 9 | **BSS138 üzerinden** |
| Lazer PWM | 10 | P-DA-01 lazer sürücü |
| Acil stop sinyali | 11 | E-stop butonu (NC) |

**Önemli:** Motorlar 24V ayrı hattan beslenir; sadece **GND ortak** olmalı. Motoru Pico'dan besleme. Enkoder 5V sinyalleri **kesinlikle** BSS138'siz Pico'ya bağlanmaz.

---

## Haberleşme protokolü (geçici UART — sonra Micro-ROS)

**Jetson → Pico:**
```
M,<steps_x>,<steps_y>,<mode>*<XOR>    motor hedefi (mutlak adim). mode: 0=manuel 1=otonom
L,<permit>,<power>*<XOR>              lazer. permit:0/1, power:0..255
H*<XOR>                               heartbeat (watchdog besler)
```
**Pico → Jetson:**
```
F,<panSteps>,<tiltSteps>,<current_mA>,<err>,<state>*<XOR>
```
`*<XOR>` = başındaki gövdenin tüm karakterlerinin XOR'u (2 haneli hex). `config.h`'de `USE_CHECKSUM false` yaparsan checksum'sız, Serial Monitor'dan elle test edebilirsin.

> **Micro-ROS'a geçiş:** Sadece `Comms.cpp` değişir. `M`/`L` → `/engagement/motor_cmd` ve `/engagement/laser_cmd` aboneliği; `F` → `/pico/feedback` yayını olur. Motor/Laser/Safety ve durum makinesi **hiç değişmez**.

---

## Test (donanım olmadan / kısmi donanımla)

1. Firmware'i Pico 2'ye yükle.
2. PC'de: `pip install pyserial`
3. `python mock_jetson.py COM5` (kendi portun).
4. Dene:
   - `m 4000 2000 1` → motorlar hedefe gider (Pico'ya bağlı sürücü/motor varsa döner).
   - `l 1 200` → lazer izni + güç (LAZERİ FİZİKSEL BAĞLAMADAN, çıkış pinini LED/ölçü aletiyle test et).
   - `auto` → 100 ms'de bir otomatik heartbeat. Kapatınca 200 ms sonra Pico güvenli moda geçmeli (feedback'te `err=1` watchdog).
5. Pico'dan gelen `F,...` satırlarını izle: konum, hata kodu, durum.

---

## GÜVENLİK UYARISI

80W lazer ciddi göz ve yanık tehlikesidir. Yazılım testlerini **lazer fiziksel olarak takılı değilken** (çıkışı LED/osiloskopla izleyerek) yapın. Gerçek lazerle test sırasında herkes lazer gözlüğü taksın, ışın yolu kapalı olsun, donanımsal acil stop erişilebilir olsun.

---

## Ekiple netleştirilecek (kodda varsayımlar)

Bu kod şu varsayımlarla yazıldı; ekiple teyit edip gerekirse `config.h`/`Motor.cpp`'de değiştirin:

1. **PID Jetson'da koşuyor** → `M` mesajı **mutlak hedef adım** taşır (Pico sadece uygular). PID Pico'da olacaksa `Motor` modülüne PID eklenir.
2. `steps_x/steps_y` **mutlak** konum. Göreli (jog) isterseniz yorum satırında belirtildi, kolayca değişir.
3. Enkoder A/B Pico'ya geliyor (`ENCODER_USED true`). Sürücü kapalı çevrimi kendi yapıyorsa `false` yapın.
4. `STEPS_PER_DEG` değerleri örnek — kendi dişli oranınıza göre ölçüp girin.
5. Homing: limit switch yoksa açılış konumu sıfır kabul edilir (`HOMING_SWITCH_USED`).
