# N2 IOT — MQTT Edition

Firmware modular untuk ESP32 DevKit V1 dengan 4 relay ACTIVE HIGH, tombol fisik, dashboard lokal, timer, jadwal harian, Wi-Fi AP/STA, Activity Log, dan MQTT over TLS ke EMQX.

## Arsitektur komunikasi

- **Cloud:** MQTT over TLS (port default 8883) ke EMQX. Tidak ada integrasi Blynk.
- **Lokal:** Dashboard HTTP dan tombol fisik tetap bekerja langsung di ESP32, tanpa bergantung pada router, internet, atau broker.
- Jika Wi-Fi/broker terputus, kontrol lokal, timer, dan jadwal tetap berjalan.

## Struktur utama

- `N2_IOT.ino` — inisialisasi dan loop utama.
- `src/wifi_manager.*` — Wi-Fi AP/STA dan reconnect.
- `src/mqtt_manager.*` — koneksi MQTT TLS, command, state, ACK, dan reconnect.
- `src/relay.*` — kontrol 4 relay dan publikasi perubahan state.
- `src/timer_schedule.*` — timer dan jadwal harian.
- `src/time_manager.*` — sinkronisasi waktu.
- `src/web_dashboard.*` — dashboard lokal dan API perangkat.
- `src/storage.*` — penyimpanan konfigurasi NVS.
- `src/activity_log.*` — riwayat kejadian.
- `src/emqx_ca.h` — sertifikat CA bawaan.

## Konfigurasi awal

1. Hubungkan ponsel ke AP `N2 IOT` (password awal `12345678`).
2. Buka `http://192.168.4.1`.
3. Pada Pengaturan Sistem, isi SSID/password Wi-Fi dan konfigurasi MQTT EMQX.
4. `Device ID` menggunakan huruf kecil, angka, atau tanda hubung; contoh `esp1`.
5. Isi host, port TLS, username, dan password khusus perangkat. CA dapat dikosongkan untuk memakai sertifikat bawaan firmware.
6. Simpan konfigurasi. Firmware mencoba tersambung otomatis saat Wi-Fi tersedia.

## MQTT topic contract

Untuk Device ID `esp1`:

| Arah | Topic | Keterangan |
|---|---|---|
| App → ESP32 | `novia/esp1/cmd/relay` | Kontrol relay |
| App → ESP32 | `novia/esp1/cmd/timer` | Mulai/batalkan timer |
| App → ESP32 | `novia/esp1/cmd/schedule` | Atur jadwal |
| ESP32 → App | `novia/esp1/state/relay` | Status 4 relay (retained) |
| ESP32 → App | `novia/esp1/state/automation` | Timer dan jadwal (retained) |
| ESP32 → App | `novia/esp1/state/status` | Online/offline, IP (retained + LWT) |
| ESP32 → App | `novia/esp1/state/ack` | Hasil perintah, berdasarkan `requestId` |

### Contoh payload

Relay:

```json
{"requestId":"req-001","channel":1,"state":true}
```

Alternatif kompatibilitas relay:

```json
{"requestId":"req-002","ch1":1,"ch2":0,"ch3":0,"ch4":1}
```

Timer (durasi dikirim dalam milidetik; aplikasi yang memakai input menit harus mengalikan menit × 60000):

```json
{"requestId":"req-003","channel":1,"action":"start","target":false,"durationMs":60000}
```

Batalkan timer:

```json
{"requestId":"req-004","channel":1,"action":"cancel"}
```

Jadwal (menit sejak 00:00, rentang 0–1439):

```json
{"requestId":"req-005","channel":1,"enabled":true,"onMinute":420,"offMinute":1020}
```

ACK diterbitkan ke `novia/esp1/state/ack`:

```json
{"requestId":"req-001","ok":true,"message":"relay_diterapkan","device":"esp1"}
```

## Build

GitHub Actions memasang ESP32 Arduino core, ArduinoJson, dan PubSubClient. Tidak ada library Blynk. Hasil build tersedia sebagai artifact `N2_IOT-firmware`.

## Catatan keamanan

- Gunakan kredensial EMQX khusus setiap perangkat, bukan akun aplikasi.
- Backup JSON berisi password Wi-Fi dan kredensial MQTT dalam teks biasa. Simpan secara pribadi.
- Dashboard lokal saat ini ditujukan untuk jaringan lokal/AP dan belum menyediakan autentikasi pengguna. Jangan membuka port dashboard langsung ke internet.

## Batas pengujian

Build CI tidak menggantikan uji perangkat fisik. Setelah flash, uji AP tanpa router, kontrol tombol, dashboard lokal, reconnect Wi-Fi/MQTT, relay via MQTT, ACK, timer, jadwal, dan restart/pemulihan konfigurasi.
