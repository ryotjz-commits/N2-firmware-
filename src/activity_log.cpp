#include "activity_log.h"
#include <Preferences.h>
#include <time.h>
#include "time_manager.h"
#include "wifi_manager.h"
#include "blynk_manager.h"

ActivityLogN2 activityLog;
static Preferences eventPrefs;

static String jsonEscape(const String& input) {
  String out;
  out.reserve(input.length() + 8);
  for (size_t i = 0; i < input.length(); ++i) {
    const char c = input[i];
    if (c == '"' || c == '\\') { out += '\\'; out += c; }
    else if (c == '\n') out += "\\n";
    else if (c == '\r') out += "\\r";
    else if ((uint8_t)c >= 0x20) out += c;
  }
  return out;
}

static String safeField(String value) {
  value.replace(";", ",");
  value.replace("\n", " ");
  value.replace("\r", " ");
  if (value.length() > 72) value.remove(72);
  return value;
}

void ActivityLogN2::begin() {
  eventPrefs.begin("n2events", false);
  nextIndex = eventPrefs.getUChar("next", 0) % MAX_EVENTS;
  storedCount = eventPrefs.getUChar("count", 0);
  if (storedCount > MAX_EVENTS) storedCount = MAX_EVENTS;
  initialized = true;
  add("SYSTEM", "N2 ESP32 mulai; riwayat sebelumnya dipertahankan");
}

void ActivityLogN2::add(const char* category, const String& message) {
  if (!initialized) return;
  const uint32_t uptime = millis() / 1000UL;
  const uint32_t epoch = (uint32_t)timeManager.epoch();
  String record = String(epoch) + ";" + String(uptime) + ";" + String(category ? category : "SYSTEM") + ";" + safeField(message);
  char key[8];
  snprintf(key, sizeof(key), "e%u", nextIndex);
  eventPrefs.putString(key, record);
  nextIndex = (uint8_t)((nextIndex + 1) % MAX_EVENTS);
  if (storedCount < MAX_EVENTS) ++storedCount;
  eventPrefs.putUChar("next", nextIndex);
  eventPrefs.putUChar("count", storedCount);
}

void ActivityLogN2::update() {
  if (!initialized) return;
  const bool wifiNow = wifiManager.connected();
  const bool blynkNow = blynkManager.connected();
  const bool timeNow = timeManager.isValid();
  if (wifiNow != lastWifi) {
    add("NETWORK", wifiNow ? "Wi-Fi tersambung" : "Wi-Fi terputus");
    lastWifi = wifiNow;
  }
  if (blynkNow != lastBlynk) {
    add("BLYNK", blynkNow ? "Blynk terhubung" : "Blynk terputus");
    lastBlynk = blynkNow;
  }
  if (timeNow && !lastTimeValid) add("TIME", "Waktu ESP32 valid setelah sinkronisasi");
  lastTimeValid = timeNow;
}

String ActivityLogN2::toJson(uint8_t limit) {
  if (limit == 0 || limit > MAX_EVENTS) limit = MAX_EVENTS;
  String json;
  json.reserve(3200);
  json = "{\"count\":"; json += String(storedCount); json += ",\"events\":[";
  const uint8_t available = storedCount < limit ? storedCount : limit;
  for (uint8_t n = 0; n < available; ++n) {
    const uint8_t index = (uint8_t)((nextIndex + MAX_EVENTS - 1 - n) % MAX_EVENTS);
    char key[8];
    snprintf(key, sizeof(key), "e%u", index);
    String record = eventPrefs.getString(key, "");
    if (!record.length()) continue;
    const int p1 = record.indexOf(';');
    const int p2 = record.indexOf(';', p1 + 1);
    const int p3 = record.indexOf(';', p2 + 1);
    if (p1 < 0 || p2 < 0 || p3 < 0) continue;
    const uint32_t epoch = (uint32_t)record.substring(0, p1).toInt();
    const uint32_t uptime = (uint32_t)record.substring(p1 + 1, p2).toInt();
    const String category = record.substring(p2 + 1, p3);
    const String message = record.substring(p3 + 1);
    if (json[json.length() - 1] != '[') json += ",";
    json += "{\"epoch\":"; json += String(epoch);
    json += ",\"uptimeSeconds\":"; json += String(uptime);
    json += ",\"category\":\""; json += jsonEscape(category); json += "\"";
    json += ",\"message\":\""; json += jsonEscape(message); json += "\"}";
  }
  json += "]}";
  return json;
}

void ActivityLogN2::clear() {
  if (!initialized) return;
  for (uint8_t i = 0; i < MAX_EVENTS; ++i) {
    char key[8];
    snprintf(key, sizeof(key), "e%u", i);
    eventPrefs.remove(key);
  }
  nextIndex = 0;
  storedCount = 0;
  eventPrefs.putUChar("next", nextIndex);
  eventPrefs.putUChar("count", storedCount);
  add("SYSTEM", "Riwayat aktivitas dibersihkan");
}
