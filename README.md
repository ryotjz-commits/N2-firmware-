# N2 IOT — ESP32 DevKit V1

Firmware modular untuk ESP32 DevKit V1, dashboard lokal AP, 4 relay ACTIVE HIGH, tombol fisik, Blynk, timer, dan jadwal harian.

## Build otomatis GitHub Actions
Workflow `.github/workflows/build.yml` memasang Arduino CLI, ESP32 core, library Blynk, lalu menyalin sketch ke folder staging bernama `N2_IOT` sebelum compile. Ini menghindari error Arduino CLI ketika nama repository GitHub berbeda dari nama file `.ino` (misalnya repository `N2-firmware-`). Workflow mendukung dua susunan: folder `N2_IOT/` di root repository, atau isi project langsung di root repository. Hasil build tersedia sebagai artifact `N2_IOT-firmware`.

## Struktur
- `N2_IOT.ino` — urutan setup/loop utama.
- `src/config.h` — pin, AP, NTP, konstanta.
- `src/storage.*` — Preferences/NVS.
- `src/relay.*` — satu pintu perubahan status relay.
- `src/button.*` — tombol debounce.
- `src/wifi_manager.*` — AP + STA dan scan WiFi.
- `src/web_dashboard.*` — web UI dan API.
- `src/blynk_manager.*` — koneksi Blynk dan V1–V4.
- `src/timer_schedule.*` — timer dan jadwal.

## Library
- ESP32 Arduino core (board package `esp32` oleh Espressif Systems)
- Blynk library (Blynk by Volodymyr Shymanskyy)
- `WiFi`, `WebServer`, `Preferences` dan `time` disediakan oleh ESP32 core.

## GitHub Actions
1. Buat repository, lalu upload seluruh folder project `N2_IOT` beserta `.github` (boleh sebagai folder `N2_IOT/` atau isinya langsung ke root repository).
2. Push ke branch `main` atau jalankan Actions manual. Workflow akan menyiapkan folder sketch dengan nama yang sesuai otomatis.
3. Buka tab Actions → workflow Build N2 IOT → unduh artifact `N2_IOT-firmware`.
4. Ekstrak artifact dan upload file `.bin` dengan esptool/ESP Flash Download Tool. Untuk compile lokal Arduino IDE, buka `N2_IOT.ino` dengan struktur folder tetap utuh.

## Akses dan konfigurasi
- AP selalu aktif: SSID `N2 IOT`, password `12345678`, dashboard `http://192.168.4.1`.
- Isi SSID/password WiFi dan kredensial Blynk di dashboard. Tekan Simpan & Restart setelah konfigurasi.
- Blynk Virtual Pin V1–V4 masing-masing CH1–CH4.
- Template ID/Name disimpan dinamis di NVS sebagai metadata. Koneksi runtime memakai Auth Token melalui `Blynk.config(token)`; Template ID/Name tidak dapat dijadikan pengganti token pada koneksi runtime standar Blynk.

## Catatan teknis penting
- Relay ACTIVE HIGH: HIGH=ON, LOW=OFF. Status disimpan setiap ada perubahan dan dipulihkan sebelum jaringan dimulai.
- Tombol memakai INPUT_PULLUP, aktif LOW, debounce 50 ms.
- NTP memakai WIB (UTC+7). Jadwal harian baru berjalan setelah waktu berhasil tersinkron.
- Pemulihan timer setelah reboot memakai sisa durasi yang tersimpan saat timer dibuat; karena jam monotonic millis() di-reset saat boot, firmware memulai ulang hitung mundur penuh dari boot. Untuk timer yang harus akurat melewati restart/padam, diperlukan RTC atau timestamp epoch NTP.
- WebServer bawaan ESP32 bersifat polling di loop; operasi scan WiFi dapat memerlukan beberapa detik. Hindari menjalankan scan berulang.
- Untuk beban induktif/mains, gunakan isolasi, sekering, enclosure, dan wiring sesuai standar keselamatan.

## Jadwal Harian Mandiri per Channel
- CH1, CH2, CH3, dan CH4 memiliki status aktif/nonaktif serta jam ON/OFF yang disimpan terpisah di Preferences.
- Dashboard menampilkan waktu ON/OFF, apakah channel sedang berada dalam periode ON, status output relay, dan perkiraan menit menuju pergantian berikutnya.
- Jadwal mendukung rentang melewati tengah malam (contoh 22:00 sampai 06:00).
- Waktu mengikuti konfigurasi WIB (UTC+7) dan memerlukan sinkronisasi NTP.

## Blynk Timer & Schedule Datastream (integration contract)

Keep the existing relay mapping V0-V3 unchanged. Add these datastreams to the
same Blynk template/device:

| Pin | Direction | Type | Meaning |
|---|---|---|---|
| V4-V7 | App -> ESP32 | String | Timer command per channel: `ON,seconds`, `OFF,seconds`, or `CANCEL` |
| V8-V11 | App -> ESP32 | Integer | Schedule ON minute-of-day (0..1439) per channel |
| V12-V15 | App -> ESP32 | Integer | Schedule OFF minute-of-day (0..1439) per channel |
| V16-V19 | App -> ESP32; ESP32 -> App | String | Write `0`/`1` to disable/enable schedule; ESP32 publishes CSV status `enabled,timerActive,remainingSeconds,onMinute,offMinute` |

Time values use WIB (UTC+7) through the existing NTP configuration. Schedule
execution is performed by the ESP32, so it does not depend on the Android app
remaining open. Timer command duration is limited to 1..604800 seconds.
