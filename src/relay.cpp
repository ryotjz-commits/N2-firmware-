#include "relay.h"
#include "config.h"
#include "storage.h"
#include "blynk_manager.h"
#include "activity_log.h"
#include "mqtt_manager.h"
Relay relay;
void Relay::begin() {
  for (uint8_t i = 0; i < RELAY_COUNT; ++i) {
    states[i] = storage.getRelay(i);
    const uint8_t inactiveLevel = RELAY_ACTIVE_HIGH ? LOW : HIGH;
    const uint8_t requestedLevel = states[i] ? (RELAY_ACTIVE_HIGH ? HIGH : LOW) : inactiveLevel;
    // Set latch ke kondisi OFF sebelum mengaktifkan output, lalu pulihkan status tersimpan.
    digitalWrite(RELAY_PINS[i], inactiveLevel);
    pinMode(RELAY_PINS[i], OUTPUT);
    digitalWrite(RELAY_PINS[i], requestedLevel);
  }
}
void Relay::setRelay(uint8_t ch,bool state,RelaySource source){ if(ch>=RELAY_COUNT)return; if(states[ch]==state)return; states[ch]=state; digitalWrite(RELAY_PINS[ch], state ? (RELAY_ACTIVE_HIGH?HIGH:LOW) : (RELAY_ACTIVE_HIGH?LOW:HIGH)); storage.setRelay(ch,state);
 const char* sourceName = "UNKNOWN";
 switch(source){case SRC_BUTTON:sourceName="TOMBOL";break;case SRC_WEB:sourceName="DASHBOARD";break;case SRC_BLYNK:sourceName="BLYNK";break;case SRC_TIMER:sourceName="TIMER";break;case SRC_SCHEDULE:sourceName="JADWAL";break;case SRC_BOOT:sourceName="BOOT";break;case SRC_MQTT:sourceName="MQTT";break;}
 activityLog.add("RELAY", String("CH")+String(ch+1)+" "+(state?"ON":"OFF")+" melalui "+sourceName);
 if(source!=SRC_BLYNK) blynkManager.syncRelay(ch,state);
 mqttManager.publishRelayState(); }
bool Relay::getRelay(uint8_t ch) const { return ch<RELAY_COUNT ? states[ch] : false; }
