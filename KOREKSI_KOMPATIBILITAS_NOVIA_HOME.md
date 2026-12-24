# Koreksi Kompatibilitas N2 Firmware ↔ Novia Home APK

Tanggal: 24 Desember 2026

## Perubahan

1. `src/mqtt_manager.cpp`: payload retained `novia/{deviceId}/state/automation` kini menyertakan `timerTarget` per channel, diambil dari data timer tersimpan (`storage.getTimer(i).target`). Ini melengkapi `timerActive`, `remainingMs`, dan `timerPaused`.
2. Tidak mengubah topic MQTT, format perintah, endpoint AP, pin relay, polaritas relay, ataupun format penyimpanan NVS.

## Dampak kompatibilitas

- APK versi sebelum koreksi tetap dapat mengabaikan properti JSON tambahan.
- APK hasil koreksi menggunakan `timerTarget` dari state ESP32 saat reconnect sehingga target timer tidak hanya bergantung pada memori sementara aplikasi.
- Timer yang dipulihkan setelah reboot tetap mengikuti perilaku firmware sebelumnya (ditahan sampai waktu valid); koreksi ini hanya melaporkan targetnya, bukan mengubah kebijakan timer.

## Verifikasi

Pemeriksaan statis dilakukan pada pasangan source firmware dan APK. Kompilasi Arduino/Android dan pengujian perangkat fisik tidak dijalankan pada lingkungan ini. Jalankan workflow GitHub Actions masing-masing sebelum flash/rilis.
