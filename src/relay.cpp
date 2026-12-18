#include "relay.h"
#include "config.h"
#include "storage.h"
#include "blynk_manager.h"
Relay relay;
void Relay::begin(){ for(uint8_t i=0;i<RELAY_COUNT;i++){ pinMode(RELAY_PINS[i],OUTPUT); states[i]=storage.getRelay(i); digitalWrite(RELAY_PINS[i], states[i] ? (RELAY_ACTIVE_HIGH?HIGH:LOW) : (RELAY_ACTIVE_HIGH?LOW:HIGH)); } }
void Relay::setRelay(uint8_t ch,bool state,RelaySource source){ if(ch>=RELAY_COUNT)return; states[ch]=state; digitalWrite(RELAY_PINS[ch], state ? (RELAY_ACTIVE_HIGH?HIGH:LOW) : (RELAY_ACTIVE_HIGH?LOW:HIGH)); storage.setRelay(ch,state); if(source!=SRC_BLYNK) blynkManager.syncRelay(ch,state); }
bool Relay::getRelay(uint8_t ch) const { return ch<RELAY_COUNT ? states[ch] : false; }
