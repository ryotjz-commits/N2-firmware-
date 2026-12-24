#pragma once
#include <Arduino.h>
#include <WiFi.h>

class WiFiManagerN2 {
public:
  void begin();
  void update();
  bool connected() const;
  String scanJson();
  bool connectSaved(bool force = false); // force membatalkan percobaan STA lama
  String statusJson() const;
private:
  uint32_t connectStartedAt = 0;
  uint32_t bootConnectAt = 0;
  bool bootConnectPending = false;
  bool apReady = false;
  void ensureAP();
  bool attemptActive = false;
  bool scanActive = false;
  bool everConnected = false;
  bool retrySavedCredentials = false;
  uint32_t nextReconnectAt = 0;
  uint8_t reconnectAttemptCount = 0;
  uint32_t reconnectDelay() const;
  String state = "belum_dihubungkan";
};
extern WiFiManagerN2 wifiManager;
