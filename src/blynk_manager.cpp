#include "blynk_manager.h"
#include "config.h"
#include "storage.h"
#include "relay.h"
#include "wifi_manager.h"
#include "timer_schedule.h"
#include "activity_log.h"

#define BLYNK_PRINT Serial
#include <BlynkSimpleEsp32.h>

BlynkManagerN2 blynkManager;

// Token hanya dibaca saat tombol Hubungkan ditekan, bukan setiap putaran loop.
void BlynkManagerN2::begin() {
  // Pulihkan token dari Preferences saat boot. Token tersimpan dianggap pernah
  // dikonfigurasi sehingga Blynk akan mencoba login otomatis setelah Wi-Fi siap.
  activeToken = storage.getString("blynk_token");
  activeToken.trim();
  if (activeToken.length()) {
    Blynk.config(activeToken.c_str());
    configured = true;
    everAuthenticated = true; // Aktifkan retry boot; token tetap diverifikasi server.
    nextRecoveryAttemptAt = 0;
    state = "menunggu_wifi_boot";
    Serial.println("[BLYNK] Token tersimpan ditemukan; koneksi otomatis menunggu Wi-Fi.");
  } else {
    state = "token_kosong";
  }
}

uint32_t BlynkManagerN2::recoveryDelay() const {
  // 3, 6, 12, 30, lalu maksimum 60 detik.
  static const uint32_t delays[] = {3000UL, 6000UL, 12000UL, 30000UL, 60000UL};
  const uint8_t index = recoveryAttemptCount < 5 ? recoveryAttemptCount : 4;
  return delays[index];
}

bool BlynkManagerN2::connectSaved() {
  if (connectRequested) return false;
  String token = storage.getString("blynk_token");
  token.trim();
  if (!token.length()) { state = "token_kosong"; return false; }
  if (Blynk.connected()) Blynk.disconnect();
  activeToken = token;
  Blynk.config(activeToken.c_str());
  configured = true;
  everAuthenticated = false; // Token baru harus membuktikan login manual terlebih dahulu.
  recoveryAttemptCount = 0;
  nextRecoveryAttemptAt = 0;
  connectRequested = true;
  connectRequestedAt = millis();
  attemptDone = false;
  wasConnected = false;
  state = "menunggu_wifi";
  return true;
}

void BlynkManagerN2::update() {
  if (Blynk.connected()) {
    Blynk.run();
    state = "terhubung";
    wasConnected = true;
    everAuthenticated = true;
    recoveryAttemptCount = 0;
    static uint32_t lastAutomationPublish = 0;
    if ((uint32_t)(millis() - lastAutomationPublish) >= 10000UL) {
      lastAutomationPublish = millis();
      for (uint8_t i = 0; i < 4; ++i) {
        ChannelSchedule schedule = storage.getSchedule(i);
        uint32_t remaining = 0;
        bool timerActive = timerSchedule.getTimerStatus(i, remaining);
        ChannelTimer timer = storage.getTimer(i);
        String status = String(schedule.enabled ? 1 : 0) + "," +
                        String(timerActive ? 1 : 0) + "," +
                        String((remaining + 999UL) / 1000UL) + "," +
                        String(timer.target ? 1 : 0) + "," +
                        String(schedule.onMinute) + "," + String(schedule.offMinute);
        Blynk.virtualWrite(20 + i, status);
      }
    }
    return;
  }

  if (wasConnected) {
    wasConnected = false;
    recoveryAttemptCount = 0;
    nextRecoveryAttemptAt = millis() + recoveryDelay();
    if (recoveryAttemptCount < 4) ++recoveryAttemptCount;
    state = wifiManager.connected() ? "blynk_terputus_menunggu_reconnect" : "menunggu_router_pulih";
  }

  if (!configured) return;

  // Permintaan manual tidak boleh menggantung selamanya ketika router mati.
  // Setelah 2 menit, pengguna dapat mencoba kembali tanpa restart ESP32.
  if (connectRequested && !attemptDone &&
      (uint32_t)(millis() - connectRequestedAt) >= WIFI_WAIT_TIMEOUT_MS) {
    connectRequested = false;
    attemptDone = true;
    state = "timeout_menunggu_wifi";
    Serial.println("[BLYNK] Timeout menunggu Wi-Fi; permintaan manual dibatalkan.");
    return;
  }

  // Satu percobaan manual. Timeout dibuat pendek agar loop kontrol tetap responsif.
  if (connectRequested && !attemptDone) {
    if (!wifiManager.connected()) {
      state = "menunggu_wifi";
      return;
    }
    attemptDone = true;
    connectRequested = false;
    state = "menghubungkan";
    const bool ok = Blynk.connect(800);
    if (ok) {
      everAuthenticated = true;
      recoveryAttemptCount = 0;
      state = "terhubung";
    } else {
      Blynk.disconnect();
      state = "gagal_periksa_token_atau_server";
    }
    return;
  }

  // Recovery hanya untuk token yang sebelumnya terbukti valid.
  if (everAuthenticated && wifiManager.connected() &&
      (int32_t)(millis() - nextRecoveryAttemptAt) >= 0) {
    nextRecoveryAttemptAt = millis() + recoveryDelay();
    if (recoveryAttemptCount < 4) ++recoveryAttemptCount;
    state = "mencoba_reconnect_blynk";
    // Batas blocking pendek. Backoff mencegah percobaan rapat saat server mati.
    if (Blynk.connect(500)) {
      state = "terhubung";
      wasConnected = true;
      recoveryAttemptCount = 0;
    } else {
      Blynk.disconnect();
      state = "reconnect_blynk_tertunda";
    }
    return;
  }

  if (everAuthenticated && !wifiManager.connected()) {
    state = "menunggu_router_pulih";
  }
}

String BlynkManagerN2::statusJson() const {
  String j = "{\"state\":\"" + state + "\",\"connected\":";
  j += Blynk.connected() ? "true" : "false";
  j += "}";
  return j;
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
    ChannelTimer timer = storage.getTimer(i);
    String status = String(schedule.enabled ? 1 : 0) + "," +
                    String(timerActive ? 1 : 0) + "," +
                    String((remaining + 999UL) / 1000UL) + "," +
                    String(timer.target ? 1 : 0) + "," +
                    String(schedule.onMinute) + "," +
                    String(schedule.offMinute);
    Blynk.virtualWrite(20 + i, status);
  }
}

// Timer command datastream V4-V7 (String): ON,minutes | OFF,minutes | CANCEL
static void handleTimerCommand(uint8_t ch, const String& raw) {
  String command = raw;
  command.trim();
  command.toUpperCase();
  if (command == "CANCEL") {
    activityLog.add("TIMER", String("Timer CH")+String(ch+1)+" dibatalkan melalui Blynk");
    timerSchedule.cancelTimer(ch);
    return;
  }
  int comma = command.indexOf(',');
  if (comma <= 0) return;
  String target = command.substring(0, comma);
  const long minutes = command.substring(comma + 1).toInt();
  if (minutes < 1 || minutes > 10080) return; // 1 minute through 7 days
  if (target != "ON" && target != "OFF") return;
  timerSchedule.startTimer(ch, target == "ON", (uint32_t)minutes * 60000UL);
}

BLYNK_WRITE(V4) { handleTimerCommand(0, param.asStr()); }
BLYNK_WRITE(V5) { handleTimerCommand(1, param.asStr()); }
BLYNK_WRITE(V6) { handleTimerCommand(2, param.asStr()); }
BLYNK_WRITE(V7) { handleTimerCommand(3, param.asStr()); }

// Schedule: V8-V11 = ON minute (0..1439), V12-V15 = OFF minute (0..1439).
// V16-V19 accepts schedule enable (0/1). V20-V23 report CSV status:
// scheduleEnabled,timerActive,remainingSeconds,timerTarget(1=ON),onMinute,offMinute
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
