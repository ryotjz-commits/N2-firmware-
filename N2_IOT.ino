#include "src/config.h"
#include "src/storage.h"
#include "src/relay.h"
#include "src/button.h"
#include "src/wifi_manager.h"
#include "src/web_dashboard.h"
#include "src/blynk_manager.h"
#include "src/timer_schedule.h"
#include "src/time_manager.h"
#include "src/activity_log.h"
#include "src/mqtt_manager.h"

void setup() {
  Serial.begin(115200);
  storage.begin();
  timeManager.begin();
  activityLog.begin();
  relay.begin();                 // Restore output sebelum WiFi/Blynk dimulai
  button.begin();
  wifiManager.begin();           // AP aktif lebih dulu.
  webDashboard.begin();          // HTTP siap sebelum STA mulai (delay 4 detik).
  mqttManager.begin();
  timerSchedule.begin();
}

void loop() {
  button.update();
  wifiManager.update();
  timeManager.update();
  webDashboard.update();
  mqttManager.update();
  timerSchedule.update();
  activityLog.update();
}
