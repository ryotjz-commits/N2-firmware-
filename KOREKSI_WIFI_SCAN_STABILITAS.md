# Koreksi Stabilitas Wi-Fi Scan – N2 IOT

## Perubahan
- Pemindaian jaringan tetap asynchronous agar loop utama tidak menunggu scan selesai.
- Mengubah scan menjadi passive scan dengan dwell 60 ms per channel untuk mengurangi gangguan radio.
- Menambahkan jeda minimum 20 detik antar pemindaian agar tombol/polling tidak memicu scan berulang.
- Scan tetap ditolak saat STA sedang terhubung atau proses koneksi sedang berjalan, demi memprioritaskan kestabilan AP/dashboard.
- Pesan UI membedakan kondisi STA sibuk dan jeda scan.

## Batas verifikasi
Perubahan source sudah diterapkan, tetapi belum dikompilasi dengan Arduino CLI dan belum diuji pada perangkat ESP32 fisik. Passive scan/dwell pendek mengurangi durasi gangguan, tetapi tidak menjamin klien AP tidak mengalami jeda saat pemindaian berlangsung.
