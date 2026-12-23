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

static bool n2AutomationPinConflict() {
  for (uint8_t ch = 0; ch < RELAY_COUNT; ++ch) {
    const uint8_t pin = storage.getRelayVPin(ch);
    if (pin >= 4 && pin <= 23) return true;
  }
  return false;
}

// Token hanya dibaca saat tombol Hubungkan ditekan, bukan setiap putaran loop.
void BlynkManagerN2::begin() {
  // Pulihkan token dari Preferences saat boot. Token tersimpan dianggap pernah
  // dikonfigurasi sehingga Blynk akan mencoba login otomatis setelah Wi-Fi siap.
  activeToken = storage.getString("blynk_token");
  activeToken.trim();
  if (activeToken.length()) {
    Blynk.config(activeToken.c_str());
    configured = true;
    // Reconnect otomatis hanya diizinkan jika token ini pernah berhasil
    // diautentikasi. Token baru/salah tidak boleh memicu retry tanpa batas.
    everAuthenticated = storage.getBool("blynk_validated", false);
    nextRecoveryAttemptAt = 0;
    state = everAuthenticated ? "menunggu_wifi_boot" : "token_perlu_verifikasi";
    Serial.println(everAuthenticated
      ? "[BLYNK] Token tervalidasi; koneksi otomatis menunggu Wi-Fi."
      : "[BLYNK] Token tersimpan belum tervalidasi; tekan Hubungkan Blynk.");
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

void BlynkManagerN2::invalidateSavedToken() {
  if (Blynk.connected()) Blynk.disconnect();
  activeToken = "";
  configured = false;
  everAuthenticated = false;
  connectRequested = false;
  attemptDone = false;
  wasConnected = false;
  recoveryAttemptCount = 0;
  nextRecoveryAttemptAt = 0;
  state = "token_perlu_verifikasi";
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
    if (!n2AutomationPinConflict() &&
        (uint32_t)(millis() - lastAutomationPublish) >= 10000UL) {
      lastAutomationPublish = millis();
      for (uint8_t i = 0; i < RELAY_COUNT; ++i) {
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
      markAuthenticated();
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
  String j; j.reserve(120);
  j = "{\"state\":\""; j += state; j += "\",\"connected\":";
  j += Blynk.connected() ? "true" : "false";
  j += "}";
  return j;
}

void BlynkManagerN2::syncRelay(uint8_t ch, bool state) {
  if (ch < RELAY_COUNT && Blynk.connected()) {
    Blynk.virtualWrite(storage.getRelayVPin(ch), state ? 1 : 0);
  }
}

void BlynkManagerN2::markAuthenticated() {
  everAuthenticated = true;
  storage.putBool("blynk_validated", true);
  recoveryAttemptCount = 0;
  nextRecoveryAttemptAt = 0;
}

void BlynkManagerN2::connectedSync() {
  Serial.println("[BLYNK] Sinkronisasi status relay CH1-CH4.");
  for (uint8_t i = 0; i < RELAY_COUNT; i++) {
    Blynk.virtualWrite(storage.getRelayVPin(i), relay.getRelay(i) ? 1 : 0);
  }
}

bool BlynkManagerN2::connected() const {
  return Blynk.connected();
}

BLYNK_CONNECTED() {
  blynkManager.markAuthenticated();
  blynkManager.connectedSync();
  // The APK disables N2 automation if any relay mapping overlaps V4-V23.
  // Do not publish status values that could overwrite a mapped relay datastream.
  if (n2AutomationPinConflict()) return;
  // Publish persisted automation state after every reconnect.
  for (uint8_t i = 0; i < RELAY_COUNT; ++i) {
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

// Dynamic dispatch follows the same per-device Virtual Pin mapping stored by N2.
// Relay mapping takes priority. If a relay uses V4-V23, the APK's N2 automation
// guard disables timer/schedule controls for that device to avoid a pin collision.
static void handleTimerCommand(uint8_t ch, const String& raw) {
  if (ch >= RELAY_COUNT) return;
  String command = raw;
  command.trim();
  command.toUpperCase();
  if (command == "CANCEL") {
    activityLog.add("TIMER", String("Timer CH") + String(ch + 1) + " dibatalkan melalui Blynk");
    timerSchedule.cancelTimer(ch);
    return;
  }
  const int comma = command.indexOf(',');
  if (comma <= 0) return;
  const String target = command.substring(0, comma);
  const long minutes = command.substring(comma + 1).toInt();
  if (minutes < 1 || minutes > 10080) return;
  if (target != "ON" && target != "OFF") return;
  timerSchedule.startTimer(ch, target == "ON", (uint32_t)minutes * 60000UL);
}

static void setScheduleEnabled(uint8_t ch, int enabled) {
  if (ch >= RELAY_COUNT) return;
  ChannelSchedule schedule = storage.getSchedule(ch);
  timerSchedule.setSchedule(ch, enabled != 0, schedule.onMinute, schedule.offMinute);
}

// One default handler is intentional: relay Virtual Pins are configurable (V0..V255),
// so fixed BLYNK_WRITE(Vx) handlers would steal some valid relay mappings.
BLYNK_WRITE_DEFAULT() {
  const int incomingPin = request.pin;

  // 1) Relay mapping first, matching the Android APK's channel order.
  for (uint8_t ch = 0; ch < RELAY_COUNT; ++ch) {
    if (incomingPin == storage.getRelayVPin(ch)) {
      relay.setRelay(ch, param.asInt() != 0, SRC_BLYNK);
      return;
    }
  }

  // 2) N2 automation datastreams. The APK disables its automation UI on any
  // relay overlap with V4-V23; mirror that guard here to prevent pin collisions.
  if (n2AutomationPinConflict()) return;
  if (incomingPin >= 4 && incomingPin <= 7) {
    handleTimerCommand((uint8_t)(incomingPin - 4), String(param.asStr()));
    return;
  }
  if (incomingPin >= 8 && incomingPin <= 11) {
    const uint8_t ch = (uint8_t)(incomingPin - 8);
    ChannelSchedule schedule = storage.getSchedule(ch);
    timerSchedule.setSchedule(ch, schedule.enabled,
                              (uint16_t)constrain(param.asInt(), 0, 1439),
                              schedule.offMinute);
    return;
  }
  if (incomingPin >= 12 && incomingPin <= 15) {
    const uint8_t ch = (uint8_t)(incomingPin - 12);
    ChannelSchedule schedule = storage.getSchedule(ch);
    timerSchedule.setSchedule(ch, schedule.enabled, schedule.onMinute,
                              (uint16_t)constrain(param.asInt(), 0, 1439));
    return;
  }
  if (incomingPin >= 16 && incomingPin <= 19) {
    setScheduleEnabled((uint8_t)(incomingPin - 16), param.asInt());
    return;
  }

  // V20-V23 are firmware-to-cloud status datastreams; all other pins are ignored.
}
