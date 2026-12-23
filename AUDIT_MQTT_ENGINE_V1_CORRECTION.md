# Audit & Koreksi MQTT Engine V1 + CA Integrated

Tanggal audit: 23 Desember 2026

## Temuan dari source ZIP

1. Dashboard sudah memiliki route `GET /` dan `GET /api/state`; route MQTT status/config tersedia, tetapi belum ada form MQTT yang bisa dipakai dari dashboard. Akibatnya konfigurasi MQTT hanya bisa dilakukan lewat HTTP API manual.
2. Dokumentasi menyebut CA certificate opsional, tetapi `saveConfig()` menolak konfigurasi jika field CA kosong. Ini membuat alur dashboard/API tidak konsisten dengan dokumentasi.
3. Inisialisasi tema memanggil `localStorage` tanpa perlindungan. Jika browser menolak akses storage untuk origin lokal, eksekusi JavaScript dapat berhenti sebelum fungsi dashboard dijalankan.
4. Respons API dashboard diasumsikan selalu JSON; jika server mengirim respons kosong/HTML, pesan error JavaScript kurang informatif.
5. PubSubClient pada versi ini mengirim publish QoS 0; ini tetap batasan V1 dan bukan jaminan QoS 1.

## Koreksi yang diterapkan

- Menambahkan form MQTT EMQX di Pengaturan Sistem: device ID esp1–esp4, host, port TLS, username, password, CA opsional, simpan, dan baca status.
- CA boleh dikosongkan; firmware otomatis memakai DigiCert Global Root G2 yang dibundel. Validasi tetap memeriksa PEM jika CA diberikan.
- Akses `localStorage` dibungkus `try/catch` agar kegagalan storage browser tidak menghentikan inisialisasi dashboard.
- Penanganan respons API non-JSON dibuat lebih jelas.
- Route `/` mengirim charset UTF-8 dan header no-cache untuk menghindari cache HTML/JS lama.
- Dokumentasi diperbarui agar sesuai dengan form MQTT yang sekarang tersedia.

## Pemeriksaan yang dilakukan

- JavaScript inline diekstrak dan lolos `node --check` (tidak ada syntax error).
- Semua ID DOM yang dirujuk langsung oleh `$()` ditemukan di HTML.
- Struktur route `/`, `/api/state`, `/api/mqtt/status`, dan `/api/mqtt/config` diperiksa di source.

## Batas verifikasi

Build Arduino/ESP32 belum dapat dijalankan di lingkungan audit ini karena `arduino-cli`/PlatformIO tidak tersedia. Karena itu ZIP ini **belum boleh dianggap compile-tested atau hardware-tested**. Jangan flash sebelum workflow GitHub Actions berhasil atau build lokal sukses. Setelah compile, uji ESP1 dahulu; jangan provision ESP2–ESP4 dulu.

Koreksi dashboard ini mengatasi kelemahan yang ditemukan di source, tetapi penyebab pasti layar putih di ponsel belum dapat dipastikan tanpa hasil uji root page setelah firmware hasil koreksi dipasang atau screenshot console/browser.

## Catatan keselamatan

- Jangan gunakan akun `novia_app` pada ESP32; gunakan akun perangkat seperti `novia_esp1`.
- Jangan bagikan password MQTT atau file backup yang berisi kredensial.
- Dashboard lokal belum memakai autentikasi; jangan expose ke jaringan yang tidak dipercaya.
- Offline policy tetap lokal: MQTT offline tidak boleh menghentikan relay, timer, jadwal, tombol fisik, atau dashboard lokal.


## Koreksi lanjutan: validasi PEM CA

Pada pengujian simpan konfigurasi dari dashboard, ditemukan bahwa konstanta CA bawaan dibungkus raw string dengan newline tepat setelah pembuka. Fungsi `saveConfig()` sebelumnya langsung memeriksa `startsWith("-----BEGIN CERTIFICATE-----")`, sehingga CA bawaan ditolak walaupun sertifikat valid. Koreksi: panggil `trim()` pada salinan CA sebelum validasi PEM. Dampak: kolom CA boleh dikosongkan dan firmware dapat menggunakan CA bawaan. Build perangkat tetap perlu diverifikasi melalui Arduino/GitHub Actions sebelum flash.


## Koreksi lanjutan 23 Desember 2026
- Memperbaiki retry Wi-Fi: kredensial salah pada koneksi awal hanya dicoba satu kali; reconnect bertahap hanya aktif setelah pernah tersambung.
- NVS kini memeriksa keberhasilan `Preferences.begin()`. Jika gagal, getter memakai fallback dan operasi tulis tidak dilakukan; endpoint konfigurasi dan restore mengembalikan HTTP 503.
- Relay disiapkan OFF sebelum status tersimpan dipulihkan; ACTIVE HIGH tidak diubah.
- Backup/restore kini menyertakan MQTT credentials dan CA certificate. Restore schema V1 lama tanpa objek MQTT tetap diterima. Semua validasi dilakukan sebelum perubahan NVS.
- JSON buffer 8 KB menggunakan alokasi dinamis, bukan stack lokal.
- Tidak ada Arduino CLI/PlatformIO pada lingkungan audit; kompilasi final harus diverifikasi melalui GitHub Actions.
