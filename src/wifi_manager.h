#pragma once
#include <Arduino.h>
#include <WiFi.h>
class WiFiManagerN2 { public: void begin(); void update(); bool connected() const; String scanJson(); private: uint32_t lastTry=0; };
extern WiFiManagerN2 wifiManager;
