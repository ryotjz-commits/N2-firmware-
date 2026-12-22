#pragma once
#include <Arduino.h>
class BlynkManagerN2 {
public:
  void begin();
  void update();
  bool connectSaved();                // true jika permintaan diterima
  void invalidateSavedToken();
  String statusJson() const;
  void syncRelay(uint8_t ch, bool state);
  void connectedSync();
  void markAuthenticated();
  bool connected() const;
private:
  bool connectRequested = false;
  bool attemptDone = false;
  bool wasConnected = false;
  bool configured = false;
  uint32_t connectRequestedAt = 0;
  static constexpr uint32_t WIFI_WAIT_TIMEOUT_MS = 120000UL;
  bool everAuthenticated = false;
  uint32_t nextRecoveryAttemptAt = 0;
  uint8_t recoveryAttemptCount = 0;
  uint32_t recoveryDelay() const;
  String activeToken;
  String state = "belum_dihubungkan";
};
extern BlynkManagerN2 blynkManager;
