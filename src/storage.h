#pragma once
#include <Arduino.h>
#include <Preferences.h>

struct ChannelSchedule { bool enabled=false; uint16_t onMinute=0; uint16_t offMinute=0; };
struct ChannelTimer { bool active=false; bool target=false; uint32_t remainingMs=0; uint32_t startedAt=0; };

class Storage {
public:
  void begin();
  bool isReady() const { return ready; }
  bool getRelay(uint8_t ch) const;
  void setRelay(uint8_t ch, bool state);
  uint8_t getRelayVPin(uint8_t ch);
  bool setRelayVPin(uint8_t ch, uint8_t pin);
  String getString(const char* key, const String& fallback="");
  void putString(const char* key, const String& value);
  bool getBool(const char* key, bool fallback=false);
  void putBool(const char* key, bool value);
  ChannelSchedule getSchedule(uint8_t ch);
  void setSchedule(uint8_t ch, const ChannelSchedule& s);
  ChannelTimer getTimer(uint8_t ch);
  void setTimer(uint8_t ch, const ChannelTimer& t);
  void clearAll();
private:
  Preferences prefs;
  bool ready = false;
  bool relayState[4] = {false,false,false,false};
};
extern Storage storage;
