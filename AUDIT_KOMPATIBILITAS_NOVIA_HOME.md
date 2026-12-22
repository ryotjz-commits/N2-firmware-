# Audit kompatibilitas N2 IOT ↔ Novia Home

## Hasil

- Relay fisik: 4 channel, ACTIVE HIGH (HIGH=ON, LOW=OFF), sesuai konfirmasi perangkat.
- Mapping relay: dinamis V0–V255, unik, tersimpan di Preferences/NVS.
- Default mapping untuk perangkat lama: CH1=V0, CH2=V1, CH3=V2, CH4=V3.
- Firmware memakai `BLYNK_WRITE_DEFAULT()` sehingga mapping tidak terkunci ke handler V0–V3.
- Mapping relay diprioritaskan sebelum handler otomatisasi.
- Jika salah satu relay memakai V4–V23, firmware menonaktifkan handler dan publikasi status timer/jadwal; APK Novia Home yang diaudit juga menonaktifkan panel otomatisasi untuk konflik rentang tersebut.
- Timer dan jadwal tetap menggunakan kontrak APK: V4–V7, V8–V15, V16–V19, status V20–V23.
- Endpoint GET `/api/state` tetap mengembalikan `channels[]` dengan field `relay` yang dibaca `LocalEspStateClient.kt`.
- Backup/restore tetap menerima backup schemaVersion 1 lama. Jika `blynkVpin` tidak ada, mapping dipulihkan ke default V0–V3.

## Sinkronisasi mapping wajib

APK saat ini menyimpan Virtual Pin relay di konfigurasi perangkat Android dan mengirim perintah langsung ke Blynk Cloud. APK belum mengirim metadata mapping tersebut ke endpoint lokal ESP32. Karena itu mapping harus disamakan manual di dua tempat:

1. Dashboard ESP32 → Sistem → Mapping Virtual Pin Relay.
2. Novia Home APK → Pengaturan perangkat → Virtual Pin, dengan urutan CH1,CH2,CH3,CH4 yang sama.

Contoh: firmware CH1=V30, CH2=V31, CH3=V32, CH4=V33; APK diisi `V30,V31,V32,V33`.

## Batas hardware

Firmware ini mengendalikan tepat 4 relay fisik. Pada Novia Home, perangkat N2 ini harus disetel `Jumlah relay = 4`. APK mendukung perangkat lain hingga 32 relay, tetapi firmware N2 ini bukan firmware 32 relay.

## Risiko yang tetap ada

- Dashboard lokal masih HTTP tanpa autentikasi aplikasi.
- File backup berisi Wi-Fi password dan Blynk Auth Token dalam plaintext.
- Password AP default masih `12345678`; ganti pada `src/config.h` sebelum dipakai di jaringan bersama.
- Build perlu diverifikasi oleh GitHub Actions Arduino workflow dengan ESP32 core dan library Blynk aktual; lingkungan audit ini tidak memiliki Arduino CLI/ESP32 SDK sehingga compile hardware tidak dapat diklaim lulus.
