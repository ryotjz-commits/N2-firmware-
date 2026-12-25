#pragma once
#include <Arduino.h>
#include <time.h>

// Pengelola waktu tunggal untuk seluruh fitur otomatisasi N2.
enum N2TimeStatus : uint8_t {
  N2_TIME_INVALID,
  N2_TIME_SYNCED,
  N2_TIME_OFFLINE_HOLDOVER
};

class N2TimeManager {
public:
  void begin();
  void onNetworkConnected();
  void update();
  bool isValid() const;
  N2TimeStatus status() const;
  const char* statusName() const;
  bool getLocalTm(struct tm &out) const;
  time_t epoch() const;
  String statusJson() const;
private:
  bool valid = false;
  bool ntpConfigured = false;
  N2TimeStatus currentStatus = N2_TIME_INVALID;
  time_t firstValidEpoch = 0;
};

extern N2TimeManager timeManager;
