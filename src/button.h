#pragma once
#include <Arduino.h>
class Button { public: void begin(); void update(); private: bool raw[4]={1,1,1,1}, stable[4]={1,1,1,1}; uint32_t changed[4]={0,0,0,0}; };
extern Button button;
