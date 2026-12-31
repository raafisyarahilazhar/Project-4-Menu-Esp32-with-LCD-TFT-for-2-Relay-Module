# RAAFI Dashboard

Dashboard IoT berbasis **ESP32** dengan layar sentuh **TFT ST7796 480x320** untuk mengontrol **kipas** dan **lampu** lewat **2 modul relay**, dilengkapi jam digital, kalkulator, dan informasi cuaca.

Seluruh kode ada di satu file: [`dashboard/dashboard.ino`](dashboard/dashboard.ino).

## Fitur

| Halaman | Fungsi |
|---|---|
| **Home** | Layar sambutan. Swipe ke atas untuk masuk menu. |
| **Main Menu** | Pilih aplikasi: Clock, Calc, Device, Weather. |
| **Clock** | Jam digital WIB (UTC+7) dari NTP, update tiap 0,5 detik. |
| **Calculator** | Kalkulator dasar: `+ - * /`, tombol `C` dan `=`. |
| **Device** | Kontrol **FAN** (relay pin 22) dan **LAMP** (relay pin 21), masing-masing tombol ON / OFF. |
| **Weather** | Cuaca terkini + prakiraan 3 hari untuk Bandung Barat dari [Open-Meteo](https://open-meteo.com/) (butuh WiFi). |

Saat boot: layar meminta kalibrasi sentuh, relay dipastikan OFF, lalu ESP32 mencoba konek WiFi dan sinkronisasi jam NTP.

## Hardware

| Komponen | Jumlah | Keterangan |
|---|---|---|
| ESP32 DevKit | 1 | Board utama, logika 3,3V |
| LCD TFT ST7796 3.5" 480x320 + touch XPT2046 | 1 | Antarmuka SPI, driver `TFT_eSPI` |
| Modul relay 1 channel | 2 | 1 untuk kipas, 1 untuk lampu. Default kode: **aktif LOW** |
| Kipas | 1 | Beban relay kipas (sisi AC) |
| Lampu | 1 | Beban relay lampu (sisi AC) |

## Wiring

### 1. Layar TFT + Touch ke ESP32

| Pin TFT / Touch | GPIO ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| MOSI (SDA/DIN) | **GPIO 13** |
| MISO | **GPIO 12** |
| SCK (CLK) | **GPIO 14** |
| CS | **GPIO 15** |
| DC (RS/A0) | **GPIO 2** |
| RST (RESET) | ke pin **EN/RST** ESP32 atau 3V3 (`TFT_RST -1`) |
| BL (LED/backlight) | **GPIO 27** |
| T_CS (touch CS) | **GPIO 33** |
| T_IRQ (touch IRQ) | tidak dipakai |

```
┌──────────────────────┐  MOSI 13, MISO 12, SCK 14  ┌──────────────────────┐
│  TFT ST7796 480x320  │◀──────────────────────────▶│                      │
│  + touch XPT2046     │  CS 15, DC 2, BL 27        │    ESP32 DevKit      │
│                      │  T_CS 33, RST → EN/RST     │                      │
└──────────────────────┘                            └──────────────────────┘
```

- GPIO 21 dan 22 tidak dipakai layar karena dipakai relay lampu dan kipas.
- Pin SDA/SCL tidak dipakai; semua komunikasi layar lewat SPI.
- Pin di atas sama persis dengan `User_Setup.h` yang dipakai di bagian [Konfigurasi TFT_eSPI](#konfigurasi-tft_espi-user_setuph).

### 2. Modul Relay ke ESP32

| Relay Kipas | Relay Lampu | ESP32 |
|---|---|---|
| VCC | VCC | VIN / 5V |
| GND | GND | GND |
| IN | – | **GPIO 22** |
| – | IN | **GPIO 21** |

```
                       ┌────────────────────┐
                       │    ESP32 DevKit    │
                       │                    │
                       │  GPIO 22 ──────────┼──▶ IN  Relay 1 (Kipas)
                       │  GPIO 21 ──────────┼──▶ IN  Relay 2 (Lampu)
                       │  5V / VIN ─────────┼──▶ VCC kedua relay
                       │  GND ──────────────┼──▶ GND kedua relay
                       └────────────────────┘
```

- Modul relay umumnya butuh 5V, sedangkan GPIO ESP32 3,3V. GND ESP32 dan GND relay **wajib disambung**.
- Default kode: relay **ON saat pin LOW** (`RELAY_ON = LOW`), OFF saat HIGH. Kalau modulmu aktif HIGH, tukar `RELAY_ON` / `RELAY_OFF` di bagian atas `dashboard.ino`.

### 3. Beban (sisi AC)

```
AC L ──┬──▶ COM Relay Kipas ──▶ NO ──▶ Kipas ──▶ AC N
       └──▶ COM Relay Lampu ──▶ NO ──▶ Lampu ──▶ AC N
```

Relay dipasang sebagai saklar di kabel **fase (L)**; beban terhubung antara kontak **NO** dan **netral (N)**.

> **Peringatan:** sisi AC bertegangan tinggi. Kerjakan saat listrik dicabut, beri selubung/isolasi, dan pastikan rating arus relay cukup untuk kipas dan lampu. Jangan menyentuh sisi AC saat rangkaian menyala.

## Library yang Dibutuhkan

| Library / Paket | Sumber | Dipakai untuk |
|---|---|---|
| **TFT_eSPI** (by Bodmer) | Library Manager → cari `TFT_eSPI` | Driver LCD ST7796, touch XPT2046, semua gambar UI |
| **ArduinoJson 6.x** (by Benoit Blanchon) | Library Manager → cari `ArduinoJson`, pilih versi **6.x** | Parsing JSON cuaca Open-Meteo (`DynamicJsonDocument`) |
| **ESP32 board package** (by Espressif) | Boards Manager → cari `esp32` | Core ESP32 + library bawaan: `WiFi`, `WiFiClientSecure`, `HTTPClient`, `SPI`, `time`, `math` |

Tidak ada library tambahan untuk relay — cukup `digitalWrite()` bawaan Arduino.

## Konfigurasi TFT_eSPI (`User_Setup.h`)

TFT_eSPI tidak membaca pin dari sketch, jadi **wajib** dikonfigurasi lewat file `User_Setup.h` di dalam folder library TFT_eSPI:

`Documents/Arduino/libraries/TFT_eSPI/User_Setup.h`

Isi aktif `User_Setup.h` yang dipakai project ini (bagian komentar dan opsi driver lain di file aslinya tidak ditampilkan):

```cpp
// ===== Section 1. Driver =====
#define ST7796_DRIVER
#define TFT_WIDTH  320
#define TFT_HEIGHT 480
// TFT_INVERSION_ON / TFT_INVERSION_OFF: tidak dipakai

// ===== Section 2. Pin ESP32 =====
#define TFT_MISO 12
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_CS   15
#define TFT_DC   2
#define TFT_RST  -1            // reset ke pin EN/RST ESP32 atau 3V3
#define TFT_BL   27            // backlight
#define TFT_BACKLIGHT_ON HIGH  // backlight nyala saat HIGH
#define TOUCH_CS 33            // CS touch XPT2046

// ===== Section 3. Font =====
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF
#define SMOOTH_FONT

// ===== Section 4. SPI =====
#define SPI_FREQUENCY        65000000
#define SPI_READ_FREQUENCY   20000000
#define SPI_TOUCH_FREQUENCY   2500000
```

Fungsi tiap pin:

| Define | Nilai | Keterangan |
|---|---|---|
| `TFT_MISO` | 12 | MISO layar |
| `TFT_MOSI` | 13 | MOSI / SDA layar |
| `TFT_SCLK` | 14 | Clock SPI |
| `TFT_CS` | 15 | Chip select layar |
| `TFT_DC` | 2 | Data/Command (RS/A0) |
| `TFT_RST` | -1 | Tidak pakai GPIO; reset disambung ke EN/RST ESP32 atau 3V3 |
| `TFT_BL` | 27 | Backlight, nyala saat HIGH |
| `TOUCH_CS` | 33 | Chip select touch XPT2046 |

Catatan:

- Kode memakai `tft.setRotation(1)` → tampilan landscape 480x320, jadi `TFT_WIDTH 320` dan `TFT_HEIGHT 480` (portrait) adalah nilai yang benar.
- `SPI_FREQUENCY 65000000` cukup tinggi; kalau layar blank/bergaris/bercak, turunkan ke `40000000` atau `27000000`.
- Kalau warna terbalik, tambahkan `#define TFT_INVERSION_ON`.
- GPIO 12 (MISO) adalah strapping pin ESP32; kalau board gagal boot saat layar tersambung, lepas MISO lalu cek ulang.
- Kalau kabel layarmu berbeda dari tabel wiring di atas, samakan pin di `User_Setup.h` dengan kabelmu.

## Cara Upload

1. Install **ESP32 board package** lewat Boards Manager, lalu pilih board ESP32 Dev Module.
2. Install **TFT_eSPI** (versi 2.5.43 atau lebih baru) dan **ArduinoJson 6.x** lewat Library Manager.
3. Ganti isi `User_Setup.h` TFT_eSPI seperti di bagian [Konfigurasi TFT_eSPI](#konfigurasi-tft_espi-user_setuph).
4. Buka `dashboard/dashboard.ino`, pilih board ESP32, upload. Serial Monitor `115200` untuk log.

## Konfigurasi

Semua di bagian atas `dashboard/dashboard.ino`:

| Konstanta | Isi |
|---|---|
| `WIFI_SSID`, `WIFI_PASS` | Kredensial WiFi (wajib untuk jam NTP & cuaca) |
| `FAN_RELAY_PIN`, `LAMP_RELAY_PIN` | Pin relay (default 22 = kipas, 21 = lampu) |
| `RELAY_ON`, `RELAY_OFF` | Level aktif modul relay (default aktif LOW) |
| `WEATHER_LAT`, `WEATHER_LON` | Koordinat cuaca (default Bandung Barat) |
| `GMT_OFFSET` | Zona waktu (default WIB, UTC+7) |

## Catatan

- Kalibrasi sentuh dilakukan setiap kali boot (hasilnya tidak disimpan permanen).
- Tanpa WiFi: halaman Clock menampilkan "WAITING FOR WIFI TIME" dan Weather menampilkan "WEATHER UNAVAILABLE".
- Halaman Weather mengambil data saat dibuka, jadi butuh koneksi WiFi dan beberapa detik untuk memuat.
