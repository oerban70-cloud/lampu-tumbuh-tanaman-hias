# Lampu Tumbuh Tanaman Hias Otomatis — ESP32 + LDR + Relay + LCD I2C

Tanaman hiasmu layu di dalam ruangan yang gelap? Alat kecil ini menyalakan
lampu tumbuh LED otomatis begitu cahaya ruangan turun di bawah 30 persen —
tanamanmu selalu dapat cahaya cukup, daunnya hijau dan tumbuh subur.

Sensor LDR membaca cahaya ruangan lewat pembagi tegangan dengan resistor
10k. Begitu gelap, relay aktif dan lampu tumbuh menyala; begitu ruangan
cukup terang, relay mati dan lampu padam. Ada hysteresis kecil (nyala di
bawah 28%, mati di atas 32%) supaya relay tidak chattering saat cahaya
di sekitar ambang. LCD menampilkan persen cahaya dan status lampu.

Video penjelasan (60 detik):
https://youtube.com/shorts/7rH-KMy9AkA

## Komponen

| Bagian | Keterangan |
|---|---|
| ESP32 DevKit | Otak alat |
| Sensor LDR | Sensor cahaya (pembagi tegangan + resistor 10k) |
| Relay 1 channel | Aktif LOW, 10A 250V |
| Lampu tumbuh LED 12V | Grow light DC 12V |
| LCD 16x2 I2C (0x27) | Tampil persen cahaya + status lampu |
| Adaptor 12V 2A | Catu lampu tumbuh |
| Kabel USB 5V | Catu ESP32 |

## Wiring

| Dari | Ke |
|---|---|
| LDR kaki 1 | ESP32 3V3 |
| LDR kaki 2 | ESP32 GPIO34 + resistor 10k ke GND |
| Relay IN | ESP32 GPIO26 (aktif LOW) |
| Relay VCC | ESP32 VIN 5V |
| Relay COM | +12V adaptor |
| Relay NO | Kabel + lampu tumbuh |
| Lampu tumbuh − | GND adaptor |
| LCD SDA | ESP32 GPIO21 |
| LCD SCL | ESP32 GPIO22 |
| LCD VCC | ESP32 VIN 5V |
| Semua GND | Digabung |

Skema lengkap: [schematic.png](schematic.png)

## Cara kerja

1. ESP32 membaca ADC GPIO34 tiap detik, lalu mengubahnya ke persen
   cahaya (0% = gelap total, 100% = terang penuh). Makin terang,
   tegangan di GPIO34 makin naik.
2. Cahaya di bawah 28% → relay ON (GPIO26 LOW), lampu tumbuh menyala.
3. Cahaya di atas 32% → relay OFF (GPIO26 HIGH), lampu padam.
4. Di antara 28% dan 32% status lampu dipertahankan (hysteresis),
   jadi relay tidak cetak-cetek saat cahaya naik-turun di sekitar ambang.
5. LCD baris 1 menampilkan persen cahaya, baris 2 menampilkan status
   lampu (NYALA/MATI).
6. Opsional: bila `USE_TELEGRAM` 1, tiap lampu berubah status,
   notifikasi Telegram terkirim ke HP.

## Konfigurasi (di awal sketch)

- `USE_TELEGRAM` (0) — kirim notifikasi Telegram. Set 1 untuk
  mengaktifkan Telegram, 0 untuk tanpa Telegram (default 0).
- `WIFI_SSID` / `WIFI_PASS` — WiFi rumahmu (hanya bila USE_TELEGRAM 1).
- `BOT_TOKEN` / `CHAT_ID` — token bot dan chat ID Telegram.
- `AMBANG_NYALA_PERSEN` (28) — di bawah ini lampu NYALA.
- `AMBANG_MATI_PERSEN` (32) — di atas ini lampu MATI.
- `INTERVAL_BACA_MS` (1000) — baca cahaya tiap 1 detik.

## Peringatan keamanan

Lampu tumbuh di rangkaian ini memakai adaptor DC 12V, BUKAN listrik
220V. Jangan sambungkan relay ke lampu 220V tanpa pengaman yang benar
— relay memutus sisi +12V DC saja di skema ini.

## Library yang dibutuhkan

| Library | Versi | Keterangan |
|---|---|---|
| LiquidCrystal_I2C | 1.1.2 | LCD 16x2 I2C |
| UniversalTelegramBot | 1.3.0 | Notifikasi Telegram (hanya bila USE_TELEGRAM 1) |
| ArduinoJson | 6.21.5 | Pendukung UniversalTelegramBot (WAJIB v6 — v7 tidak dipakai di sini) |

Semua library di atas juga tersedia sebagai ZIP di folder [`libraries/`](libraries/)
— install lewat Arduino IDE: Sketch → Include Library → Add .ZIP Library.

## Compile

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 LampuTumbuhTanamanHias
```

Terverifikasi 9 Des 2026: sketch 304.025 byte (23% flash),
RAM 24.488 byte (7%), ESP32 core 4.0.0.

## Lisensi

MIT — lihat [LICENSE](LICENSE).
