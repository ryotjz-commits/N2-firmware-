# Audit & Patch MQTT Recovery — 2026-12-31

Firmware sebelumnya sudah mengirim relay dan automation retained saat MQTT connect dan secara periodik. Patch menambahkan command `novia/{deviceId}/cmd/sync` agar aplikasi dapat meminta snapshot baru setelah subscribe/reconnect.

Saat menerima `cmd/sync`, firmware mengirim ulang:
- `novia/{deviceId}/state/relay` (retained)
- `novia/{deviceId}/state/automation` (retained)
- `novia/{deviceId}/state/status` (retained)

Tidak ada perubahan pin relay, payload relay/timer/schedule, Wi-Fi, dashboard lokal, maupun penyimpanan konfigurasi.

Build firmware belum dijalankan pada toolchain Arduino/ESP32 dalam lingkungan audit ini; wajib compile dan uji perangkat fisik sebelum flash.
