# N2 IOT — Audit Stabilitas dan AP+STA

Tanggal: 25 Desember 2026

## Perubahan utama

- Menata urutan `setup()` agar NVS, waktu, log, relay, tombol, dan timer siap sebelum jaringan/MQTT.
- Menata `loop()` agar tombol, timer, jadwal, dan dashboard lokal diproses sebelum MQTT.
- Memastikan mode `WIFI_AP_STA` dipertahankan sepanjang hidup perangkat.
- SoftAP `N2 IOT` (`192.168.4.1`) diaktifkan saat boot dan tidak dimatikan saat STA tersambung ke router.
- Menambahkan pemeriksaan berkala SoftAP; AP hanya diinisialisasi ulang bila alamat AP benar-benar hilang.
- Menonaktifkan Wi-Fi sleep untuk mengurangi latency dan putus-sambung.
- Mengganti retry Wi-Fi dengan state machine non-blocking: timeout 30 detik, lalu backoff 3/6/12/30/60 detik dan retry berulang, termasuk saat kredensial pertama kali gagal.
- Memperbaiki tombol Hubungkan agar selalu menerapkan ulang kredensial tersimpan, termasuk saat password berubah tetapi SSID tetap sama.
- Menambahkan validasi SSID (1–32 karakter) dan password (kosong untuk jaringan terbuka atau 8–64 karakter) sebelum menyimpan.
- Menambahkan informasi status AP (aktif, SSID, IP, jumlah klien) ke JSON status Wi-Fi.
- Pemindaian Wi-Fi ditolak saat STA tersambung atau sedang mencoba koneksi agar tidak mengganggu kanal radio.

## Temuan audit pada ZIP masukan

1. **Retry awal Wi-Fi berhenti setelah satu kegagalan.** `connectSaved()` menonaktifkan `retrySavedCredentials`, sedangkan retry hanya diizinkan setelah STA pernah berhasil tersambung. Ini membuat perangkat tidak mencoba kembali otomatis bila password/router gagal pada boot pertama.
2. **Kredensial baru dapat tidak diterapkan.** Bila STA masih tersambung ke router lama, `connectSaved()` langsung mengembalikan sukses tanpa memeriksa apakah SSID tersimpan berbeda.
3. **Urutan startup kurang ideal.** MQTT dan web dimulai sebelum pemulihan timer selesai. Risiko race kecil, tetapi timer sebaiknya siap sebelum layanan jaringan menerima perintah.
4. **Prioritas loop.** Operasi MQTT dapat menunggu operasi socket; karena itu kontrol lokal dan timer sekarang diproses lebih dahulu.

## Perilaku AP+STA yang perlu dipahami

ESP32 menggunakan satu radio untuk AP dan STA. Saat STA tersambung ke router, kanal radio SoftAP dapat mengikuti kanal router. Jadi AP tetap aktif dan dapat diakses, tetapi kanalnya tidak selalu tetap di kanal 1. Jika router mengganti kanal, perangkat AP yang terhubung langsung ke N2 mungkin perlu tersambung ulang.

SSID AP: `N2 IOT`  
Password AP: `12345678`  
Alamat dashboard: `http://192.168.4.1`

## Batas verifikasi

- Source telah diperiksa dan alur Wi-Fi/AP+STA diperbaiki.
- Kompilasi Arduino ESP32 belum dapat dijalankan di lingkungan audit ini karena `arduino-cli` tidak tersedia.
- Belum ada uji fisik ESP32/router/EMQX. Keberhasilan AP+STA, retry, kestabilan beban relay, dan MQTT TLS tetap perlu diuji pada perangkat.
