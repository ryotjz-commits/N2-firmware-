# N2 IOT — ESP32 DevKit V1

Firmware modular untuk ESP32 DevKit V1, dashboard lokal AP, 4 relay ACTIVE HIGH, tombol fisik, Blynk, timer, dan jadwal harian.

## Build otomatis GitHub Actions
Push folder ini ke repository GitHub. Workflow `.github/workflows/build.yml` memasang Arduino CLI, ESP32 core, library Blynk, lalu compile. Hasil build tersedia sebagai artifact `N2_IOT-firmware`.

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
1. Buat repository, upload seluruh isi folder `N2_IOT` ke root repository (termasuk `.github`).
2. Push ke branch `main` atau jalankan Actions manual.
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
