#include "storage.h"

Storage storage;

void Storage::begin() {
  ready = prefs.begin("n2iot", false);
  if (!ready) {
    Serial.println("[NVS] ERROR: Preferences namespace n2iot gagal dibuka; konfigurasi tidak dapat dibaca/ditulis.");
    for (uint8_t i = 0; i < 4; ++i) relayState[i] = false;
    return;
  }
  for (uint8_t i = 0; i < 4; ++i) {
    char key[8];
    snprintf(key, sizeof(key), "r%u", i);
    relayState[i] = prefs.getBool(key, false);
  }
  Serial.println("[NVS] Preferences siap.");
}

bool Storage::getRelay(uint8_t ch) const { return ch < 4 ? relayState[ch] : false; }

uint8_t Storage::getRelayVPin(uint8_t ch) {
  if (ch >= 4 || !ready) return ch < 4 ? ch : 0;
  char key[8]; snprintf(key, sizeof(key), "rv%u", ch);
  return prefs.getUChar(key, ch);
}

bool Storage::setRelayVPin(uint8_t ch, uint8_t pin) {
  if (ch >= 4 || !ready) return false;
  char key[8]; snprintf(key, sizeof(key), "rv%u", ch);
  return prefs.putUChar(key, pin) > 0;
}

void Storage::setRelay(uint8_t ch, bool state) {
  if (ch >= 4) return;
  relayState[ch] = state; // Runtime relay tetap dapat dikendalikan walau NVS gagal.
  if (!ready) return;
  char key[8]; snprintf(key, sizeof(key), "r%u", ch);
  prefs.putBool(key, state);
}

String Storage::getString(const char* key, const String& fallback) { return ready ? prefs.getString(key, fallback) : fallback; }
void Storage::putString(const char* key, const String& value) { if (ready) prefs.putString(key, value); }
bool Storage::getBool(const char* key, bool fallback) { return ready ? prefs.getBool(key, fallback) : fallback; }
void Storage::putBool(const char* key, bool value) { if (ready) prefs.putBool(key, value); }

ChannelSchedule Storage::getSchedule(uint8_t ch) {
  ChannelSchedule s; if (ch >= 4 || !ready) return s;
  char key[12]; snprintf(key, sizeof(key), "se%u", ch); s.enabled = prefs.getBool(key, false);
  snprintf(key, sizeof(key), "son%u", ch); s.onMinute = prefs.getUShort(key, 0);
  snprintf(key, sizeof(key), "sof%u", ch); s.offMinute = prefs.getUShort(key, 0);
  return s;
}

void Storage::setSchedule(uint8_t ch, const ChannelSchedule& s) {
  if (ch >= 4 || !ready) return;
  char key[12]; snprintf(key, sizeof(key), "se%u", ch); prefs.putBool(key, s.enabled);
  snprintf(key, sizeof(key), "son%u", ch); prefs.putUShort(key, s.onMinute);
  snprintf(key, sizeof(key), "sof%u", ch); prefs.putUShort(key, s.offMinute);
}

ChannelTimer Storage::getTimer(uint8_t ch) {
  ChannelTimer t; if (ch >= 4 || !ready) return t;
  char key[12]; snprintf(key, sizeof(key), "ta%u", ch); t.active = prefs.getBool(key, false);
  snprintf(key, sizeof(key), "tt%u", ch); t.target = prefs.getBool(key, false);
  snprintf(key, sizeof(key), "tr%u", ch); t.remainingMs = prefs.getUInt(key, 0);
  return t;
}

void Storage::setTimer(uint8_t ch, const ChannelTimer& t) {
  if (ch >= 4 || !ready) return;
  char key[12]; snprintf(key, sizeof(key), "ta%u", ch); prefs.putBool(key, t.active);
  snprintf(key, sizeof(key), "tt%u", ch); prefs.putBool(key, t.target);
  snprintf(key, sizeof(key), "tr%u", ch); prefs.putUInt(key, t.remainingMs);
}

void Storage::clearAll() {
  if (ready) prefs.clear();
  for (uint8_t i = 0; i < 4; ++i) relayState[i] = false;
}
