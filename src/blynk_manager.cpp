#include "blynk_manager.h"
#include "config.h"
#include "storage.h"
#include "relay.h"
#include "wifi_manager.h"
#include "timer_schedule.h"

#define BLYNK_PRINT Serial
#include <BlynkSimpleEsp32.h>

BlynkManagerN2 blynkManager;

// Terapkan token terbaru dari dashboard. Template ID dan Name berasal dari config.h.
void BlynkManagerN2::applyToken(const String& rawToken) {
  String token = rawToken;
  token.trim();
  if (token == activeToken) return;

  if (Blynk.connected()) {
    Blynk.disconnect();
  }

  activeToken = token;
  configured = false;
  if (activeToken.length() == 0) {
    Serial.println("[BLYNK] Auth Token kosong; koneksi dinonaktifkan.");
    return;
  }

  Blynk.config(activeToken.c_str());
  configured = true;
  lastTry = 0;
  Serial.println("[BLYNK] Auth Token diperbarui dari dashboard.");
}

void BlynkManagerN2::begin() {
  Serial.print("[BLYNK] Template ID: ");
  Serial.println(BLYNK_TEMPLATE_ID);
  Serial.print("[BLYNK] Template Name: ");
  Serial.println(BLYNK_TEMPLATE_NAME);
  applyToken(storage.getString("blynk_token"));
}

void BlynkManagerN2::update() {
  // Periksa perubahan token setiap loop, sehingga token baru tidak memerlukan upload firmware.
  String savedToken = storage.getString("blynk_token");
  savedToken.trim();
  if (savedToken != activeToken) {
    applyToken(savedToken);
  }

  if (!configured || !wifiManager.connected()) return;

  if (Blynk.connected()) {
    Blynk.run();
    static uint32_t lastAutomationPublish = 0;
    if (millis() - lastAutomationPublish >= 5000UL) {
      lastAutomationPublish = millis();
      for (uint8_t i = 0; i < 4; ++i) {
        ChannelSchedule schedule = storage.getSchedule(i);
        uint32_t remaining = 0;
        bool timerActive = timerSchedule.getTimerStatus(i, remaining);
        String status = String(schedule.enabled ? 1 : 0) + "," +
                        String(timerActive ? 1 : 0) + "," +
                        String(remaining / 1000UL) + "," +
                        String(schedule.onMinute) + "," +
                        String(schedule.offMinute);
        Blynk.virtualWrite(16 + i, status);
      }
    }
    return;
  }

  if (lastTry == 0 || millis() - lastTry >= BLYNK_RETRY_MS) {
    lastTry = millis();
    Serial.println("[BLYNK] Menghubungkan ke blynk.cloud:80 ...");
    // Beri waktu koneksi yang cukup untuk DNS dan autentikasi.
    bool ok = Blynk.connect(5000);
    if (ok) {
      Serial.println("[BLYNK] Terhubung.");
    } else {
      Serial.println("[BLYNK] Koneksi gagal; akan mencoba kembali.");
    }
  }
}

void BlynkManagerN2::syncRelay(uint8_t ch, bool state) {
  if (ch < 4 && Blynk.connected()) {
    Blynk.virtualWrite(BLYNK_VPINS[ch], state ? 1 : 0);
  }
}

void BlynkManagerN2::connectedSync() {
  Serial.println("[BLYNK] Sinkronisasi status relay CH1-CH4.");
  for (uint8_t i = 0; i < 4; i++) {
    Blynk.virtualWrite(BLYNK_VPINS[i], relay.getRelay(i) ? 1 : 0);
  }
}

bool BlynkManagerN2::connected() const {
  return Blynk.connected();
}

BLYNK_CONNECTED() {
  blynkManager.connectedSync();
  // Publish persisted automation state after every reconnect.
  for (uint8_t i = 0; i < 4; ++i) {
    ChannelSchedule schedule = storage.getSchedule(i);
    uint32_t remaining = 0;
    bool timerActive = timerSchedule.getTimerStatus(i, remaining);
    String status = String(schedule.enabled ? 1 : 0) + "," +
                    String(timerActive ? 1 : 0) + "," +
                    String(remaining / 1000UL) + "," +
                    String(schedule.onMinute) + "," +
                    String(schedule.offMinute);
    Blynk.virtualWrite(16 + i, status);
  }
}

// Timer command datastream V4-V7 (String): ON,seconds | OFF,seconds | CANCEL
static void handleTimerCommand(uint8_t ch, const String& raw) {
  String command = raw;
  command.trim();
  command.toUpperCase();
  if (command == "CANCEL") {
    timerSchedule.cancelTimer(ch);
    return;
  }
  int comma = command.indexOf(',');
  if (comma <= 0) return;
  String target = command.substring(0, comma);
  uint32_t seconds = (uint32_t)command.substring(comma + 1).toInt();
  if (seconds == 0 || seconds > 604800UL) return; // maximum seven days
  if (target != "ON" && target != "OFF") return;
  timerSchedule.startTimer(ch, target == "ON", seconds * 1000UL);
}

BLYNK_WRITE(V4) { handleTimerCommand(0, param.asStr()); }
BLYNK_WRITE(V5) { handleTimerCommand(1, param.asStr()); }
BLYNK_WRITE(V6) { handleTimerCommand(2, param.asStr()); }
BLYNK_WRITE(V7) { handleTimerCommand(3, param.asStr()); }

// Schedule: V8-V11 = ON minute (0..1439), V12-V15 = OFF minute (0..1439).
// V16-V19 accepts enable (0/1) and reports status as CSV:
// enabled,timerActive,remainingSeconds,onMinute,offMinute
static void setScheduleEnabled(uint8_t ch, int enabled) {
  ChannelSchedule schedule = storage.getSchedule(ch);
  timerSchedule.setSchedule(ch, enabled != 0, schedule.onMinute, schedule.offMinute);
}
BLYNK_WRITE(V8)  { ChannelSchedule s=storage.getSchedule(0); timerSchedule.setSchedule(0,s.enabled,constrain(param.asInt(),0,1439),s.offMinute); }
BLYNK_WRITE(V9)  { ChannelSchedule s=storage.getSchedule(1); timerSchedule.setSchedule(1,s.enabled,constrain(param.asInt(),0,1439),s.offMinute); }
BLYNK_WRITE(V10) { ChannelSchedule s=storage.getSchedule(2); timerSchedule.setSchedule(2,s.enabled,constrain(param.asInt(),0,1439),s.offMinute); }
BLYNK_WRITE(V11) { ChannelSchedule s=storage.getSchedule(3); timerSchedule.setSchedule(3,s.enabled,constrain(param.asInt(),0,1439),s.offMinute); }
BLYNK_WRITE(V12) { ChannelSchedule s=storage.getSchedule(0); timerSchedule.setSchedule(0,s.enabled,s.onMinute,constrain(param.asInt(),0,1439)); }
BLYNK_WRITE(V13) { ChannelSchedule s=storage.getSchedule(1); timerSchedule.setSchedule(1,s.enabled,s.onMinute,constrain(param.asInt(),0,1439)); }
BLYNK_WRITE(V14) { ChannelSchedule s=storage.getSchedule(2); timerSchedule.setSchedule(2,s.enabled,s.onMinute,constrain(param.asInt(),0,1439)); }
BLYNK_WRITE(V15) { ChannelSchedule s=storage.getSchedule(3); timerSchedule.setSchedule(3,s.enabled,s.onMinute,constrain(param.asInt(),0,1439)); }
BLYNK_WRITE(V16) { setScheduleEnabled(0, param.asInt()); }
BLYNK_WRITE(V17) { setScheduleEnabled(1, param.asInt()); }
BLYNK_WRITE(V18) { setScheduleEnabled(2, param.asInt()); }
BLYNK_WRITE(V19) { setScheduleEnabled(3, param.asInt()); }
// CH1 = V0
BLYNK_WRITE(V0) {
  relay.setRelay(0, param.asInt() != 0, SRC_BLYNK);
}
// CH2 = V1
BLYNK_WRITE(V1) {
  relay.setRelay(1, param.asInt() != 0, SRC_BLYNK);
}
// CH3 = V2
BLYNK_WRITE(V2) {
  relay.setRelay(2, param.asInt() != 0, SRC_BLYNK);
}
// CH4 = V3
BLYNK_WRITE(V3) {
  relay.setRelay(3, param.asInt() != 0, SRC_BLYNK);
}
