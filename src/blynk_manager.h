#pragma once
#include <Arduino.h>
class BlynkManagerN2 {
public:
  void begin();
  void update();
  void connectSaved();                 // Satu percobaan per klik Hubungkan
  String statusJson() const;
  void syncRelay(uint8_t ch, bool state);
  void connectedSync();
  bool connected() const;
private:
  bool connectRequested = false;
  bool attemptDone = false;
  bool wasConnected = false;
  bool configured = false;
  bool everAuthenticated = false;
  uint32_t nextRecoveryAttemptAt = 0;
  String activeToken;
  String state = "belum_dihubungkan";
};
extern BlynkManagerN2 blynkManager;
