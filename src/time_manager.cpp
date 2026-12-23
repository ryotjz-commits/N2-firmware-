#include "time_manager.h"
#include "config.h"
#include <WiFi.h>
#include <sys/time.h>

N2TimeManager timeManager;

static constexpr time_t N2_MIN_VALID_EPOCH = 1704067200; // 2024-01-01 00:00:00 UTC

void N2TimeManager::begin() {
  // Validitas tidak dipulihkan dari NVS. Tanpa RTC, setelah reboot kita
  // wajib menunggu sinkronisasi NTP baru sebelum menjalankan jadwal/pemulihan timer.
  valid = false;
  ntpConfigured = false;
  currentStatus = N2_TIME_INVALID;
  firstValidEpoch = 0;
}

void N2TimeManager::onNetworkConnected() {
  // SNTP berjalan asinkron; update() akan menerima waktu setelah epoch valid.
  configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);
  ntpConfigured = true;
}

void N2TimeManager::update() {
  const time_t now = time(nullptr);
  if (!valid && now >= N2_MIN_VALID_EPOCH) {
    valid = true;
    firstValidEpoch = now;
  }

  if (!valid) {
    currentStatus = N2_TIME_INVALID;
    return;
  }

  currentStatus = (WiFi.status() == WL_CONNECTED)
                    ? N2_TIME_SYNCED
                    : N2_TIME_OFFLINE_HOLDOVER;
}

bool N2TimeManager::isValid() const { return valid; }
N2TimeStatus N2TimeManager::status() const { return currentStatus; }

time_t N2TimeManager::epoch() const {
  return valid ? time(nullptr) : 0;
}

const char* N2TimeManager::statusName() const {
  switch (currentStatus) {
    case N2_TIME_SYNCED: return "SYNCED";
    case N2_TIME_OFFLINE_HOLDOVER: return "OFFLINE_HOLDOVER";
    default: return "TIME_INVALID";
  }
}

bool N2TimeManager::getLocalTm(struct tm &out) const {
  if (!valid) return false;
  const time_t now = time(nullptr);
  if (now < N2_MIN_VALID_EPOCH) return false;
  return localtime_r(&now, &out) != nullptr;
}

String N2TimeManager::statusJson() const {
  String local = "";
  struct tm ti;
  if (getLocalTm(ti)) {
    char buffer[24];
    if (strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &ti) > 0) local = buffer;
  }

  String json; json.reserve(180);
  json = "{\"valid\":";
  json += valid ? "true" : "false";
  json += ",\"status\":\"";
  json += statusName();
  json += "\",\"epoch\":";
  json += String((uint32_t)epoch());
  json += ",\"firstValidEpoch\":";
  json += String((uint32_t)firstValidEpoch);
  json += ",\"localTime\":\"";
  json += local;
  json += "\"}";
  return json;
}
