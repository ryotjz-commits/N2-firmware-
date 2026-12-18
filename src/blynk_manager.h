#pragma once
#include <Arduino.h>

class BlynkManagerN2 {
public:
  void begin();
  void update();
  void syncRelay(uint8_t ch, bool state);
  void connectedSync();
  bool connected() const;
private:
  uint32_t lastTry = 0;
  bool configured = false;
  String activeToken;
  void applyToken(const String& token);
};

extern BlynkManagerN2 blynkManager;
