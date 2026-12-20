#pragma once
#include <Arduino.h>
#include <WiFi.h>

class WiFiManagerN2 {
public:
  void begin();
  void update();
  bool connected() const;
  String scanJson();
  void connectSaved();                 // Hanya dipanggil dari tombol Hubungkan
  String statusJson() const;
private:
  uint32_t connectStartedAt = 0;
  bool attemptActive = false;
  bool scanActive = false;
  bool everConnected = false;
  uint32_t nextReconnectAt = 0;
  String state = "belum_dihubungkan";
};
extern WiFiManagerN2 wifiManager;
