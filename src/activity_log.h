#pragma once
#include <Arduino.h>

// Riwayat aktivitas lokal, dibatasi agar penggunaan NVS dan RAM terkendali.
class ActivityLogN2 {
public:
  void begin();
  void update();
  void add(const char* category, const String& message);
  String toJson(uint8_t limit = 24);
  void clear();
private:
  static constexpr uint8_t MAX_EVENTS = 24;
  uint8_t nextIndex = 0;
  uint8_t storedCount = 0;
  bool initialized = false;
  bool lastWifi = false;
  bool lastBlynk = false;
  bool lastTimeValid = false;
};

extern ActivityLogN2 activityLog;
