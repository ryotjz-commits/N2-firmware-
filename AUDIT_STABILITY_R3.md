# Laporan Stability Audit N2 IOT — r3

Tanggal: 24 Desember 2026

## Dasar diagnosis
ELF yang diunggah cocok dengan hash yang dilaporkan Serial Monitor. Backtrace pertama berakhir pada `String::concat`/`String::changeBuffer` saat lambda kedua `WebDashboard::begin()` menangani `/api/state`. Backtrace berikutnya menunjukkan heap corruption sudah ada ketika WebServer mengirim data melalui Wi-Fi. Dengan demikian lokasi deteksi kuat mengarah pada jalur dashboard/String, tetapi bukan bukti tunggal lokasi penulisan memori yang pertama kali merusak heap.

## Perubahan r3
1. HTML dashboard dicache sekali dan dikembalikan melalui `const String&`, menghindari alokasi/penyalinan ulang halaman besar pada setiap request.
2. `/api/state` membangun JSON dengan kapasitas yang di-reserve, append terpisah, serta escaping karakter JSON pada nama channel. Nama field dan bentuk payload dipertahankan.
3. `/api/health` dan `/api/events` memakai buffer String yang di-reserve dan mengurangi temporary concatenation.
4. Hasil scan Wi-Fi melakukan reserve sesuai jumlah hasil.
5. Polling browser diperlambat menjadi state 5 detik, health 15 detik, events 30 detik.

## Bagian yang dipertahankan
- Pin relay, tombol, dan urutan channel tidak diubah.
- Polaritas relay tetap ACTIVE HIGH.
- Mapping Virtual Pin tetap dinamis dan kontrak Blynk/APK tetap sama.
- Endpoint API dan field JSON tidak diubah.
- Konfigurasi MQTT/EMQX tidak diubah. Log `Config=INCOMPLETE` tetap berarti kredensial MQTT belum lengkap; bukan bukti penyebab panic.

## Verifikasi dan batas
Pemeriksaan source dilakukan terhadap backtrace ELF dan source r2. Tidak tersedia Arduino CLI/ESP32 compiler pada lingkungan ini, sehingga ZIP r3 belum dinyatakan berhasil dikompilasi. GitHub Actions harus dijalankan sebelum upload. Setelah compile, uji dashboard AP/STA dan seluruh endpoint tanpa beban AC; pantau freeHeap/minFreeHeap dan pastikan tidak ada `CORRUPT HEAP`/Guru Meditation. Baru setelah stabil, uji relay dengan beban terisolasi dan prosedur keselamatan listrik yang sesuai.
