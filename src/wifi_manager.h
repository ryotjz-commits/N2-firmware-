#pragma once
#include <Arduino.h>
#include <WiFi.h>

class WiFiManagerN2 {
public:
  void begin();
  void update();
  bool connected() const;
  String scanJson();
  bool connectSaved();                // true jika percobaan baru dimulai
  String statusJson() const;
private:
  uint32_t connectStartedAt = 0;
  bool attemptActive = false;
  bool scanActive = false;
  uint32_t nextScanAllowedAt = 0;
  bool everConnected = false;
  bool retrySavedCredentials = false;
  uint32_t nextReconnectAt = 0;
  uint8_t reconnectAttemptCount = 0;
  uint32_t reconnectDelay() const;
  String state = "belum_dihubungkan";
};
extern WiFiManagerN2 wifiManager;
