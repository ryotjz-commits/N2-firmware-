#pragma once
#include <Arduino.h>
class BlynkManagerN2 { public: void begin(); void update(); void syncRelay(uint8_t ch,bool state); void connectedSync(); private: uint32_t lastTry=0; bool configured=false; };
extern BlynkManagerN2 blynkManager;
