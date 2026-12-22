# Audit kompatibilitas firmware N2 IOT ↔ APK Novia Home Multi ESP

Tanggal audit: 22 Desember 2026

## Ringkasan
APK yang diaudit memakai Blynk Cloud HTTPS Device API untuk kontrol relay, pembacaan relay, status hardware, serta timer/jadwal N2. Firmware N2 memakai koneksi Blynk IoT langsung dari ESP32. Keduanya berkomunikasi melalui datastream Virtual Pin yang sama.

## Kontrak yang cocok
- Jumlah relay firmware: 4. Pada APK, perangkat ini wajib disetel `Jumlah relay = 4`.
- Polaritas: `RELAY_ACTIVE_HIGH = true` (HIGH = ON, LOW = OFF), sesuai konfirmasi pengguna.
- Mapping relay: dinamis V0–V255, unik, default firmware CH1–CH4 = V0,V1,V2,V3. Mapping harus identik dengan urutan `blynkVirtualPins` pada APK.
- Handler firmware `BLYNK_WRITE_DEFAULT()` memproses pin relay yang dikonfigurasi sebelum rentang otomatisasi.
- Timer: V4–V7, payload String `ON,menit`, `OFF,menit`, atau `CANCEL`.
- Jadwal: V8–V11 menit ON, V12–V15 menit OFF, V16–V19 enable 0/1.
- Status otomatisasi: V20–V23 String CSV enam field: `scheduleEnabled,timerActive,remainingSeconds,timerTarget,onMinute,offMinute`.
- APK menonaktifkan UI timer/jadwal bila salah satu relay memakai V4–V23; firmware menerapkan guard yang sama.
- Endpoint lokal `/api/state` menyediakan `channels[].relay` dalam format Boolean, sesuai `LocalEspStateClient.kt`.
- Endpoint mapping `/api/blynk/mapping` mempertahankan konfigurasi mapping di NVS.

## Koreksi firmware pada paket ini
1. Status token Blynk yang pernah berhasil diverifikasi kini disimpan persisten sebagai `blynk_validated` di Preferences.
2. Token yang baru disimpan otomatis ditandai belum tervalidasi. Pengguna harus menekan Hubungkan Blynk sekali.
3. Saat boot, firmware hanya melakukan reconnect otomatis bila token tersimpan sebelumnya memang pernah berhasil login. Token kosong/salah yang belum pernah berhasil tidak memicu retry otomatis tanpa batas.
4. Login sukses melalui koneksi manual atau callback `BLYNK_CONNECTED` menandai token tervalidasi. Setelah itu reconnect otomatis dengan backoff tetap aktif ketika router/server pulih.

## Konfigurasi wajib agar APK dan firmware satu perangkat
1. APK: protokol `Blynk Cloud HTTPS API`, relay count `4`, isi Auth Token yang sama dengan dashboard firmware.
2. APK dan firmware: samakan mapping CH1, CH2, CH3, CH4 secara persis. Contoh `V30,V31,V32,V33` di kedua sisi.
3. Template ID/Name Blynk pada `src/config.h` harus cocok dengan template tempat device/token dibuat.
4. Datastream Blynk harus dibuat sesuai tipe di README firmware: V4–V7 String, V8–V19 Integer, V20–V23 String.
5. APK saat ini tidak mengirim mapping ke ESP32 secara otomatis. Simpan mapping di dashboard lokal ESP32 dan masukkan nilai sama di konfigurasi APK.

## Batas verifikasi
Audit dilakukan dengan membaca kedua source ZIP. Lingkungan ini tidak menyediakan Arduino CLI/ESP32 toolchain maupun Android SDK/Gradle build environment; karena itu laporan ini tidak mengklaim firmware atau APK telah dikompilasi/diuji perangkat keras pada sesi audit ini. Jalankan GitHub Actions firmware dan Android workflow, lalu uji relay satu per satu tanpa beban AC terlebih dahulu.
