// Lampu Tumbuh Tanaman Hias Otomatis — ESP32 + LDR + Relay + LCD I2C
//
// Cara kerja:
//  - Sensor cahaya LDR (pembagi tegangan dengan resistor 10k) dibaca
//    lewat pin ADC ESP32 tiap detik, lalu diubah ke persen cahaya
//    (0% = gelap total, 100% = terang penuh).
//  - Bila cahaya di bawah ambang nyala, relay aktif (LOW) dan lampu
//    tumbuh LED menyala; bila cahaya sudah cukup terang, relay mati
//    dan lampu padam. Hysteresis kecil (ambang nyala 28%, ambang mati
//    32%) supaya relay tidak chattering saat cahaya di sekitar ambang.
//  - LCD 16x2 I2C menampilkan persen cahaya + status lampu (NYALA/MATI).
//  - Opsional: notifikasi Telegram tiap lampu berubah status
//    (set USE_TELEGRAM 1 dan isi WIFI_SSID, WIFI_PASS, BOT_TOKEN,
//    CHAT_ID; default 0 = tanpa Telegram, tanpa WiFi).
//
// Wiring:
//  - LDR : satu kaki -> 3V3, kaki lain -> GPIO34 + resistor 10k ke GND
//          (semakin terang, tegangan di GPIO34 semakin naik)
//  - Relay 1 channel aktif LOW : IN -> GPIO26, VCC -> VIN 5V, GND -> GND
//  - Lampu tumbuh LED 12V : +12V adaptor -> COM relay,
//    NO relay -> kabel + lampu, kabel - lampu -> GND adaptor
//    (relay memutus sisi +12V; JANGAN pakai lampu 220V di rangkaian ini)
//  - LCD 16x2 I2C (0x27) : SDA -> GPIO21, SCL -> GPIO22,
//    VCC -> VIN 5V, GND -> GND
//  - Adaptor 12V 2A : +12V -> COM relay + (tidak ke ESP32),
//    GND adaptor digabung dengan GND ESP32
//  - Catu ESP32 : kabel USB 5V (atau VIN 5V dari adaptor 5V terpisah)
//
// Library yang dibutuhkan (semua tersedia di Library Manager):
//  - LiquidCrystal_I2C 1.1.2
//  - UniversalTelegramBot 1.3.0 (hanya bila USE_TELEGRAM 1)
//  - ArduinoJson 6.21.5 (hanya bila USE_TELEGRAM 1)
// Compile: arduino-cli compile --fqbn esp32:esp32:esp32 LampuTumbuhTanamanHias

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ---------- KONFIGURASI ----------
#define USE_TELEGRAM 0  // 1 = kirim notifikasi Telegram, 0 = tanpa Telegram

#define PIN_LDR_ADC 34         // ADC1, input-only: titik tengah pembagi LDR + 10k
#define PIN_RELAY_IN 26        // relay aktif LOW
#define PIN_SDA_LCD 21
#define PIN_SCL_LCD 22
#define ALAMAT_LCD 0x27

#define ADC_MAKS 4095          // resolusi ADC ESP32 12 bit
#define AMBANG_NYALA_PERSEN 28 // di bawah ini lampu NYALA
#define AMBANG_MATI_PERSEN 32  // di atas ini lampu MATI (hysteresis 4%)
#define INTERVAL_BACA_MS 1000  // baca cahaya tiap 1 detik

const char *WIFI_SSID = "NAMA_WIFI";
const char *WIFI_PASS = "PASSWORD_WIFI";
const char *BOT_TOKEN = "TOKEN_BOT_TELEGRAM";
const char *CHAT_ID = "CHAT_ID_TELEGRAM";

LiquidCrystal_I2C lcd(ALAMAT_LCD, 16, 2);

bool lampuNyala = false;
int persenCahaya = 100;
unsigned long bacaTerakhir = 0;

#if USE_TELEGRAM
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>
WiFiClientSecure telegramClient;
UniversalTelegramBot bot(BOT_TOKEN, telegramClient);

void hubungWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long mulai = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - mulai < 15000) {
    delay(500);
  }
}

void kirimTelegram(const String &pesan) {
  if (WiFi.status() != WL_CONNECTED) return;
  bot.sendMessage(CHAT_ID, pesan, "");
}
#else
void hubungWiFi() {}
void kirimTelegram(const String &) {}
#endif

// Baca ADC lalu ubah ke persen cahaya (0 = gelap, 100 = terang).
// LDR ke 3V3 + resistor 10k ke GND: makin terang, tegangan ADC makin naik.
int bacaPersenCahaya() {
  int adc = analogRead(PIN_LDR_ADC);
  int persen = (adc * 100) / ADC_MAKS;
  if (persen < 0) persen = 0;
  if (persen > 100) persen = 100;
  return persen;
}

// Atur relay dengan hysteresis: nyala di bawah ambang nyala,
// mati di atas ambang mati, diam di antaranya (anti chattering).
// Kembalikan true bila status lampu berubah.
bool aturLampu(int persen) {
  bool target = lampuNyala;
  if (persen < AMBANG_NYALA_PERSEN) target = true;
  if (persen > AMBANG_MATI_PERSEN) target = false;
  if (target == lampuNyala) return false;
  lampuNyala = target;
  digitalWrite(PIN_RELAY_IN, lampuNyala ? LOW : HIGH);  // relay aktif LOW
  return true;
}

void tampilLCD(int persen) {
  lcd.setCursor(0, 0);
  lcd.print("Cahaya: ");
  lcd.print(persen);
  lcd.print("%   ");
  lcd.setCursor(0, 1);
  lcd.print("Lampu: ");
  lcd.print(lampuNyala ? "NYALA " : "MATI  ");
  lcd.print(persen < AMBANG_NYALA_PERSEN ? "<28%" : "     ");
}

void setup() {
  pinMode(PIN_RELAY_IN, OUTPUT);
  digitalWrite(PIN_RELAY_IN, HIGH);  // relay mati saat awal (aktif LOW)
  analogReadResolution(12);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Lampu Tumbuh");
  lcd.setCursor(0, 1);
  lcd.print("Tanaman Hias");

  hubungWiFi();
  delay(1500);
  lcd.clear();
}

void loop() {
  unsigned long sekarang = millis();
  if (sekarang - bacaTerakhir < INTERVAL_BACA_MS) return;
  bacaTerakhir = sekarang;

  persenCahaya = bacaPersenCahaya();
  bool berubah = aturLampu(persenCahaya);
  tampilLCD(persenCahaya);

  if (berubah && USE_TELEGRAM) {
    String pesan = lampuNyala
      ? "Cahaya ruangan " + String(persenCahaya) + "% — lampu tumbuh NYALA."
      : "Cahaya ruangan " + String(persenCahaya) + "% — lampu tumbuh MATI.";
    kirimTelegram(pesan);
  }
}
