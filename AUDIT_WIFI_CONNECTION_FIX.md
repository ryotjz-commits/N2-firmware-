# Audit Wi-Fi AP/STA — MQTT-only build

## Temuan
- Manager sebelumnya menghentikan percobaan koneksi setelah satu timeout 20 detik pada koneksi awal.
- `retrySavedCredentials` diset `false` saat tombol Hubungkan ditekan, sehingga kegagalan awal tidak dipulihkan otomatis.
- Status dashboard hanya menampilkan label state; kode status Wi-Fi dan informasi backoff belum terlihat.
- AP+STA dipertahankan dan pemindaian jaringan memang ditolak saat STA sedang menghubungkan/terhubung.

## Perubahan
- Wi-Fi sleep dinonaktifkan untuk mengurangi masalah kompatibilitas/power-save selama asosiasi.
- Timeout percobaan dinaikkan menjadi 30 detik.
- Reconnect dengan exponential backoff diaktifkan untuk koneksi awal maupun koneksi yang pernah berhasil.
- Status API Wi-Fi menambahkan `statusCode`, `attemptActive`, `retryEnabled`, `retryAttempt`, dan `retryInMs`.
- Dashboard menampilkan kode status dan informasi percobaan ulang.

## Batasan
ESP32 hanya mendukung Wi-Fi 2.4 GHz. Router harus menyediakan SSID 2.4 GHz dan mode keamanan yang kompatibel (umumnya WPA2-Personal/AES). Firmware tidak dapat tersambung ke SSID 5 GHz-only atau WPA3-only pada semua konfigurasi.

## Uji perangkat wajib
1. Router 2.4 GHz WPA2-Personal/AES, SSID terlihat, password benar.
2. SSID 2.4 GHz gabungan dengan 5 GHz/band steering.
3. Router direstart saat ESP32 sedang berjalan.
4. Router mati lalu hidup kembali.
5. Pastikan AP lokal `192.168.4.1` tetap dapat diakses selama STA gagal.
6. Catat `state` dan `statusCode` dari `/api/state` → `wifi` setelah percobaan gagal.

Perubahan ini belum membuktikan koneksi fisik berhasil; hasil akhir perlu diuji pada router pengguna.
