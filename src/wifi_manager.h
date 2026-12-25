#pragma once
#include <Arduino.h>
#include <WiFi.h>

class WiFiManagerN2 {
public:
  void begin();
  void update();
  bool connected() const;
  String scanJson();
  bool connectSaved();                // Memulai koneksi STA; AP lokal tidak dimatikan.
  String statusJson() const;
private:
  void startStaAttempt(const String& ssid, const String& pass);
  void scheduleReconnect(const char* reason);
  void ensureAccessPoint();
  uint32_t connectStartedAt = 0;
  uint32_t nextReconnectAt = 0;
  uint32_t nextApCheckAt = 0;
  bool attemptActive = false;
  bool scanActive = false;
  bool staWasConnected = false;
  bool retrySavedCredentials = false;
  uint8_t reconnectAttemptCount = 0;
  String activeTargetSsid;
  String state = "belum_dihubungkan";
  uint32_t reconnectDelay() const;
};
extern WiFiManagerN2 wifiManager;
