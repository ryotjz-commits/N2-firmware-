#include "src/config.h"
#include "src/storage.h"
#include "src/relay.h"
#include "src/button.h"
#include "src/wifi_manager.h"
#include "src/web_dashboard.h"
#include "src/timer_schedule.h"
#include "src/time_manager.h"
#include "src/activity_log.h"
#include "src/mqtt_manager.h"

void setup() {
  Serial.begin(115200);

  // 1. Siapkan konfigurasi dan layanan lokal terlebih dahulu.
  storage.begin();
  timeManager.begin();
  activityLog.begin();
  relay.begin();          // Pulihkan output relay sebelum jaringan aktif.
  button.begin();
  timerSchedule.begin();  // Pulihkan timer sebelum MQTT menerima perintah.

  // 2. Nyalakan AP+STA, lalu MQTT sebagai layanan cloud opsional.
  wifiManager.begin();
  mqttManager.begin();

  // 3. Dashboard lokal mulai setelah seluruh manager siap.
  webDashboard.begin();
}

void loop() {
  // Prioritaskan kontrol lokal dan otomatisasi agar tidak tertahan proses MQTT.
  button.update();
  wifiManager.update();
  timeManager.update();
  timerSchedule.update();
  webDashboard.update();
  activityLog.update();

  // MQTT berada paling akhir: koneksi cloud tidak boleh menjadi prasyarat
  // bagi relay, tombol fisik, timer, jadwal, maupun dashboard AP lokal.
  mqttManager.update();
}
