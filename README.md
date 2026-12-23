# N2 IOT — ESP32 DevKit V1

Firmware modular untuk ESP32 DevKit V1, dashboard lokal AP, 4 relay ACTIVE HIGH, tombol fisik, Blynk, timer, dan jadwal harian.

## Build otomatis GitHub Actions
Workflow `.github/workflows/build.yml` memasang Arduino CLI, ESP32 core, library Blynk, lalu menyalin sketch ke folder staging bernama `N2_IOT` sebelum compile. Ini menghindari error Arduino CLI ketika nama repository GitHub berbeda dari nama file `.ino` (misalnya repository `N2-firmware-`). Workflow mendukung dua susunan: folder `N2_IOT/` di root repository, atau isi project langsung di root repository. Hasil build tersedia sebagai artifact `N2_IOT-firmware`.

## Struktur
- `N2_IOT.ino` — urutan setup/loop utama.
- `src/config.h` — pin, AP, NTP, konstanta.
- `src/storage.*` — Preferences/NVS.
- `src/relay.*` — satu pintu perubahan status relay.
- `src/button.*` — tombol debounce.
- `src/wifi_manager.*` — AP + STA dan scan WiFi.
- `src/web_dashboard.*` — web UI dan API.
- `src/blynk_manager.*` — koneksi Blynk dan mapping Virtual Pin relay dinamis.
- `src/timer_schedule.*` — timer dan jadwal.
- `src/time_manager.*` — validasi waktu NTP dan mode offline holdover.

## Library
- ESP32 Arduino core (board package `esp32` oleh Espressif Systems)
- Blynk library (Blynk by Volodymyr Shymanskyy)
- `WiFi`, `WebServer`, `Preferences` dan `time` disediakan oleh ESP32 core.

## GitHub Actions
1. Buat repository, lalu upload seluruh folder project `N2_IOT` beserta `.github` (boleh sebagai folder `N2_IOT/` atau isinya langsung ke root repository).
2. Push ke branch `main` atau jalankan Actions manual. Workflow akan menyiapkan folder sketch dengan nama yang sesuai otomatis.
3. Buka tab Actions → workflow Build N2 IOT → unduh artifact `N2_IOT-firmware`.
4. Ekstrak artifact dan upload file `.bin` dengan esptool/ESP Flash Download Tool. Untuk compile lokal Arduino IDE, buka `N2_IOT.ino` dengan struktur folder tetap utuh.

## Akses dan konfigurasi
- AP selalu aktif: SSID `N2 IOT`, password `12345678`, dashboard `http://192.168.4.1`.
- Isi SSID/password WiFi dan kredensial Blynk di dashboard. Tekan Simpan & Restart setelah konfigurasi.
- Mapping Virtual Pin relay dapat diatur dari dashboard lokal pada menu Sistem. Default tetap V0–V3 untuk kompatibilitas lama. Samakan nomor pin CH1–CH4 di APK dengan mapping firmware.
- Virtual Pin relay boleh dipilih dari V0–V255 dan harus unik. Jika salah satu relay memakai V4–V23, pin tersebut diprioritaskan sebagai relay dan panel Timer/Jadwal N2 pada APK otomatis dinonaktifkan untuk perangkat itu.
- APK saat ini menyimpan mapping di konfigurasi perangkat Android dan tidak mengirimkannya otomatis ke firmware. Setelah mengubah mapping di firmware, ubah nilai yang sama di konfigurasi Novia Home.
- Template ID/Name ditetapkan saat kompilasi melalui `src/config.h`. Auth Token perangkat disimpan di NVS dan dipakai saat koneksi runtime melalui `Blynk.config(token)`.

## Catatan teknis penting
- Relay ACTIVE HIGH: HIGH=ON, LOW=OFF. Status disimpan setiap ada perubahan dan dipulihkan sebelum jaringan dimulai.
- Tombol memakai INPUT_PULLUP, aktif LOW, debounce 50 ms.
- NTP memakai WIB (UTC+7). N2 Time Manager memvalidasi epoch NTP pada setiap boot. Setelah valid, waktu tetap berjalan dengan clock monotonic ESP32 saat internet terputus selama perangkat tetap menyala (OFFLINE_HOLDOVER).
- Kebijakan Fail Safe: timer hasil pemulihan dari NVS ditahan sampai waktu NTP valid kembali. Setelah valid, timer dilanjutkan dari checkpoint terakhir; waktu selama ESP32 kehilangan daya tidak dikurangkan karena tanpa RTC tidak dapat diketahui. Timer baru yang dimulai manual tetap dapat berjalan offline menggunakan millis(). Jadwal harian ditahan sampai NTP valid pada boot tersebut.
- WebServer bawaan ESP32 bersifat polling di loop; operasi scan WiFi dapat memerlukan beberapa detik. Hindari menjalankan scan berulang.
- Untuk beban induktif/mains, gunakan isolasi, sekering, enclosure, dan wiring sesuai standar keselamatan.

## Jadwal Harian Mandiri per Channel
- CH1, CH2, CH3, dan CH4 memiliki status aktif/nonaktif serta jam ON/OFF yang disimpan terpisah di Preferences.
- Dashboard menampilkan waktu ON/OFF, apakah channel sedang berada dalam periode ON, status output relay, dan perkiraan menit menuju pergantian berikutnya.
- Jadwal mendukung rentang melewati tengah malam (contoh 22:00 sampai 06:00).
- Waktu mengikuti konfigurasi WIB (UTC+7) dan memerlukan sinkronisasi NTP.


## Stabilitas koneksi (revisi)

- Menyimpan SSID/password Wi-Fi tidak memulai koneksi. Tekan **Hubungkan** secara terpisah untuk satu percobaan koneksi.
- Menyimpan Auth Token Blynk tidak memulai login. Tekan **Hubungkan Blynk** untuk satu percobaan login.
- Koneksi Wi-Fi memiliki batas waktu 20 detik. Jika gagal, percobaan dihentikan dan AP lokal tetap aktif. Tidak ada retry otomatis dengan kredensial yang salah.
- Koneksi Blynk menggunakan satu percobaan terbatas (timeout 800 ms) per klik. Jika token salah, tidak ada loop retry otomatis.
- Scan Wi-Fi dijalankan asynchronous agar tidak menahan loop utama selama pemindaian.
- Pemeriksaan waktu jadwal menggunakan timeout 0 ms agar loop utama tidak tertahan menunggu NTP.
- Perubahan relay yang tidak mengubah status tidak menulis ulang NVS, mengurangi penulisan flash yang tidak perlu.
- Saat boot, level output dipersiapkan sebelum pin diubah menjadi OUTPUT untuk mengurangi risiko glitch.

Setelah mengganti password router atau Auth Token, simpan dahulu lalu tekan tombol Hubungkan yang sesuai. Jika koneksi gagal, dashboard lokal tetap tersedia di **192.168.4.1** melalui AP **N2 IOT**.


### Kebijakan reconnect setelah revisi stabilitas
- WiFi salah pada percobaan pertama: tidak ada retry otomatis. AP lokal tetap aktif.
- Setelah WiFi pernah berhasil terhubung, putus router memicu pemulihan otomatis dengan jeda bertahap 3, 6, 12, 30, lalu maksimum 60 detik.
- Token Blynk salah pada login manual pertama: tidak ada retry otomatis.
- Jika token pernah berhasil login, lalu WiFi/router terputus, Blynk menunggu WiFi pulih dan mencoba reconnect dengan timeout 500 ms serta jeda bertahap 3, 6, 12, 30, lalu maksimum 60 detik.
- Mengganti token melalui dashboard menghapus status token tervalidasi; token baru harus dihubungkan manual sekali.


## Kontrak timer Blynk dan dashboard (revisi)
- Timer selalu dikirim dalam satuan menit pada Android, dashboard lokal, dan Blynk: `ON,minutes` atau `OFF,minutes` pada V4–V7.
- Rentang valid adalah 1–10080 menit (maksimal 7 hari). Firmware mengonversi menit menjadi milidetik secara internal.
- V16–V19 menerima enable jadwal (`0`/`1`). V20–V23 mengembalikan CSV `scheduleEnabled,timerActive,remainingSeconds,timerTarget,onMinute,offMinute` dan harus bertipe String/Text. Pisahkan datastream status dari datastream perintah agar tidak terjadi konflik.

- Timer aktif menyimpan checkpoint sisa waktu ke NVS setiap 60 detik, bukan setiap loop. Timer hasil pemulihan ditahan sampai NTP valid (Fail Safe); setelah itu countdown dilanjutkan dari checkpoint. Timer baru yang dimulai manual berjalan dengan millis() meskipun internet tidak tersedia.

### Pemetaan Blynk untuk APK N2 IOT
| Virtual Pin | Fungsi | Tipe datastream |
|---|---|---|
| Mapping CH1–CH4 | Pin relay dinamis yang dipilih di dashboard firmware dan disamakan di APK | Integer (0/1) |
| V4–V7 | Perintah timer `ON,menit`, `OFF,menit`, atau `CANCEL` (jika tidak bentrok mapping relay) | String |
| V8–V11 | Waktu ON CH1–CH4 (menit sejak 00:00; jika otomatisasi aktif) | Integer |
| V12–V15 | Waktu OFF CH1–CH4 (menit sejak 00:00; jika otomatisasi aktif) | Integer |
| V16–V19 | Enable jadwal CH1–CH4 (0/1; jika otomatisasi aktif) | Integer |
| V20–V23 | Status otomatisasi CSV (6 field; output hanya saat otomatisasi aktif) | String |

Pastikan datastream V4–V7 dan V20–V23 bertipe String. V20–V23 adalah output status saja dan tidak boleh dipakai sebagai input perintah. Jika mapping relay memakai salah satu V4–V23, firmware memprioritaskan relay dan menonaktifkan seluruh handler/publikasi otomatisasi; APK juga menonaktifkan panel Timer/Jadwal berdasarkan pemeriksaan konflik.


## Penyempurnaan koneksi Wi-Fi dan Blynk
- Permintaan koneksi Wi-Fi ganda ditolak saat percobaan atau scan sedang berlangsung.
- Status `WL_CONNECT_FAILED` tidak langsung memutus percobaan; koneksi diberi waktu sampai batas 20 detik agar kegagalan sementara tidak salah dikategorikan.
- Reconnect Wi-Fi setelah router pernah berhasil tersambung menggunakan backoff 3/6/12/30/60 detik. Kredensial yang gagal pada koneksi manual pertama tetap tidak dicoba otomatis.
- Scan Wi-Fi tetap asynchronous dan ditolak saat STA sedang terhubung atau sedang mencoba koneksi, untuk menghindari gangguan radio pada koneksi router/Blynk.
- Percobaan Blynk manual dibatasi 800 ms; reconnect otomatis dibatasi 500 ms dan memakai backoff 3/6/12/30/60 detik. Token yang belum pernah tervalidasi tidak mendapat retry otomatis.
- API mengembalikan HTTP 409 jika permintaan koneksi ditolak karena proses lain sedang berjalan.
- AP lokal, relay, timer, dan jadwal tetap menjadi jalur lokal yang tidak bergantung pada keberhasilan Blynk.

### Perbaikan stabilitas tambahan
- Permintaan **Hubungkan Blynk** yang menunggu Wi-Fi sekarang dibatalkan otomatis setelah 120 detik. Status berubah menjadi `timeout_menunggu_wifi`; pengguna dapat menekan Hubungkan Blynk lagi setelah router tersedia. Ini mencegah permintaan manual menggantung tanpa batas.
- Prioritas otomatisasi per channel: **timer mengungguli jadwal harian**. Selama timer aktif, jadwal tidak dapat menimpa relay. Setelah timer selesai atau dibatalkan, jadwal aktif dihitung kembali dan dapat mengambil alih sesuai waktu saat itu.
- Ketika jadwal dinonaktifkan, jadwal berhenti mengendalikan relay dan tidak memaksa relay ke OFF.

## Stability hardening update (21 Dec 2026)

Perubahan pada paket ini:
- Kredensial Wi-Fi dan Blynk dikirim melalui request body `application/x-www-form-urlencoded`, bukan query string URL. Form password Wi-Fi juga dikosongkan setelah penyimpanan berhasil.
- Auto-reconnect Wi-Fi kini ditahan selama pemindaian jaringan asinkron berlangsung agar operasi radio tidak bertumpuk.
- Alur AP lokal, relay, timer, jadwal, dan datastream Blynk tidak diubah.

Catatan keamanan dan batasan yang masih perlu diketahui:
- Dashboard HTTP lokal masih belum memiliki autentikasi aplikasi. Lindungi akses fisik/jaringan AP dan jangan menghubungkan perangkat ke jaringan yang tidak dipercaya. Penambahan login perlu dirancang terpisah agar tidak memutus kompatibilitas dashboard dan klien Android yang sudah berjalan.
- Pengiriman kredensial di body mengurangi kebocoran melalui URL/log URL, tetapi dashboard masih memakai HTTP tanpa TLS. Ini bukan enkripsi end-to-end.
- Timer tetap memakai checkpoint NVS berkala 60 detik; setelah listrik padam, sisa timer dapat bertambah hingga kira-kira satu interval checkpoint. Tidak ada RTC/backup clock yang dipakai untuk menghitung waktu mati secara presisi.
- Build dan pengujian perangkat keras tetap harus dijalankan pada ESP32 DevKit V1 serta akun/server Blynk yang digunakan.


## Koreksi Stability Hardened (boot reconnect & timer channel)

- Saat boot, ESP32 tetap menyalakan SoftAP lokal lalu membaca SSID/password tersimpan dan memulai koneksi STA otomatis. Jika router belum tersedia, percobaan diulang dengan backoff hingga maksimal 60 detik.
- Saat boot, token Blynk tersimpan dimuat kembali dan dikonfigurasi. Setelah Wi-Fi tersambung, perangkat mencoba login Blynk otomatis dan mengulang dengan backoff jika server/token belum dapat dijangkau.
- Pemilih channel pada tab Timer mempertahankan pilihan pengguna selama dashboard melakukan refresh status berkala; pilihan CH2–CH4 tidak lagi kembali ke CH1.

## N2 Device Health Center V1
- Dashboard tab **Sistem** menampilkan panel Device Health Center.
- Data diperbarui setiap 5 detik melalui endpoint lokal `GET /api/health`.
- Metrik: uptime, model/revisi chip, frekuensi CPU, free heap, minimum free heap, total heap, PSRAM, ukuran sketch, ruang sketch/OTA, Wi-Fi RSSI, jumlah klien SoftAP, status Blynk, status waktu, dan alasan reset terakhir.
- Status empat relay, timer (termasuk status ditahan dan sisa waktu), serta jadwal ditampilkan sebagai snapshot diagnostik.
- Fitur ini bersifat read-only dan tidak mengubah relay, timer, schedule, koneksi, atau konfigurasi perangkat.
- V1 belum menyimpan riwayat gangguan secara permanen; data reset reason menunjukkan alasan reset terakhir yang dilaporkan ESP32.


## N2 Activity Log & Monitoring Navigation V1

- Added a dedicated **Monitor** tab grouping Device Health Center and Activity Log.
- Added persistent Activity Log in a separate Preferences namespace (`n2events`), retaining up to 24 newest events without changing existing device configuration keys.
- Records relay changes with source (button, dashboard, Blynk, timer, schedule), timer start/cancel/completion, schedule configuration, Wi-Fi/Blynk transitions, time validity, boot, restart, and reset requests.
- Added read-only `GET /api/events` and log-only `POST /api/events/clear` endpoints. Clearing activity history does not erase device configuration.
- Existing Home, Timer, Schedule, Wi-Fi, and System pages and their IDs/endpoints are retained.

Build validation is required using the repository GitHub Actions Arduino ESP32 workflow before flashing hardware.


## Backup & Restore V1
- Added JSON export/import in the System page and `/api/backup` + `/api/restore` endpoints.
- Backup includes Wi-Fi SSID/password, Blynk Auth Token, four channel names, daily schedules, and current timer checkpoint/remaining duration.
- Runtime relay output is deliberately excluded; restore does not force relays ON/OFF. Restored active timers enter the existing reboot recovery policy and remain paused until NTP is valid.
- Restore validates product/schema, required fields, channel count, credential lengths, schedule ranges, and timer bounds before writing any NVS values. Invalid files leave existing settings untouched. A successful restore restarts the ESP32.
- Activity history and browser-only theme preference are not included.
- Backup JSON contains Wi-Fi password and Blynk token in plaintext. Store it securely; the local dashboard endpoints currently rely on local-network/AP access and do not provide user authentication.
- ArduinoJson is installed by the GitHub Actions workflow for JSON parsing/serialization.


## Koreksi audit kompatibilitas APK Novia Home (22 Desember 2026)

Status autentikasi Blynk yang pernah berhasil kini disimpan persisten pada Preferences dengan key `blynk_validated`. Token baru yang disimpan melalui dashboard ditandai belum tervalidasi dan memerlukan tombol **Hubungkan Blynk**. Pada boot, reconnect otomatis hanya berjalan untuk token yang sebelumnya telah berhasil login. Ini mencegah token salah yang tersimpan memicu percobaan koneksi berulang tanpa batas. Rincian kontrak pin dan pengaturan APK ada di `AUDIT_KOMPATIBILITAS_NOVIA_HOME.md`.


## Koreksi audit lanjutan (23 Desember 2026)
- Wi-Fi tidak lagi mengulang otomatis kredensial yang gagal pada percobaan pertama; retry bertahap hanya diaktifkan setelah STA pernah berhasil terhubung.
- Preferences/NVS memeriksa hasil `begin()`. Jika namespace gagal dibuka, pembacaan memakai nilai fallback, penulisan NVS dihentikan, kontrol runtime relay tetap tersedia, dan endpoint konfigurasi/restore terkait mengembalikan HTTP 503.
- Inisialisasi relay menyiapkan output dalam kondisi OFF terlebih dahulu sebelum memulihkan status relay tersimpan. Polaritas tetap ACTIVE HIGH.
- Backup JSON kini menyertakan konfigurasi MQTT (device ID, host, port, username, password, CA). Restore tetap menerima backup schema V1 lama tanpa objek MQTT; konfigurasi MQTT divalidasi sebelum penulisan NVS.
- Dokumen JSON besar memakai alokasi dinamis agar tidak menempatkan buffer 8 KB pada stack handler WebServer.
- Validasi kompilasi Arduino dan hardware tetap wajib dilakukan. Lingkungan audit ini tidak memiliki Arduino CLI/PlatformIO, sehingga paket tidak dinyatakan compile-tested.


## Stability hardening r3 (24 Dec 2026)
- Dashboard HTML halaman utama dicache di satu `String` statis dan dikembalikan sebagai referensi konstan, sehingga request berulang tidak membuat salinan HTML besar.
- Endpoint `/api/state` dan `/api/health` menggunakan kapasitas `String` yang di-reserve dan penambahan fragmen terpisah; menghindari rangkaian temporary `String`/realloc saat polling. Nama channel di-escape untuk JSON.
- Riwayat `/api/events` menyiapkan kapasitas output dan menghindari beberapa concatenation sementara.
- JSON hasil scan Wi-Fi menyiapkan kapasitas sesuai jumlah jaringan.
- Polling dashboard dikurangi dari 2 detik menjadi 5 detik; health dari 10 menjadi 15 detik; activity dari 20 menjadi 30 detik. Kontrak endpoint dan nama field tidak berubah.
- Backtrace ELF yang cocok dengan firmware menunjukkan crash terdeteksi saat `String::concat/realloc` pada handler `/api/state`, dan kemudian heap yang telah rusak terdeteksi saat pengiriman respons jaringan. Ini mengarahkan hardening ke alokasi String/dashboard, tetapi tidak membuktikan bahwa handler tersebut adalah titik awal korupsi heap.
- Paket ini belum compile-tested di sesi ini karena Arduino CLI/ESP32 toolchain tidak tersedia. Wajib jalankan GitHub Actions dan uji perangkat sebelum dipakai mengendalikan beban.
