#include "storage.h"
Storage storage;
void Storage::begin(){ prefs.begin("n2iot", false); for(uint8_t i=0;i<4;i++){ char k[8]; snprintf(k,sizeof(k),"r%u",i); relayState[i]=prefs.getBool(k,false); } }
bool Storage::getRelay(uint8_t ch) const { return ch<4 ? relayState[ch] : false; }
uint8_t Storage::getRelayVPin(uint8_t ch) {
  if (ch >= 4) return 0;
  char key[8];
  snprintf(key, sizeof(key), "rv%u", ch);
  return prefs.getUChar(key, ch); // Backward-compatible defaults V0, V1, V2, V3.
}
bool Storage::setRelayVPin(uint8_t ch, uint8_t pin) {
  if (ch >= 4) return false;
  char key[8];
  snprintf(key, sizeof(key), "rv%u", ch);
  return prefs.putUChar(key, pin) > 0;
}
void Storage::setRelay(uint8_t ch,bool state){ if(ch>=4)return; relayState[ch]=state; char k[8]; snprintf(k,sizeof(k),"r%u",ch); prefs.putBool(k,state); }
String Storage::getString(const char* key,const String& fallback) { return prefs.getString(key,fallback); }
void Storage::putString(const char* key,const String& value){ prefs.putString(key,value); }
bool Storage::getBool(const char* key,bool fallback){ return prefs.getBool(key,fallback); }
void Storage::putBool(const char* key,bool value){ prefs.putBool(key,value); }
ChannelSchedule Storage::getSchedule(uint8_t ch) { ChannelSchedule s; if(ch>=4)return s; char k[12]; snprintf(k,sizeof(k),"se%u",ch); s.enabled=prefs.getBool(k,false); snprintf(k,sizeof(k),"son%u",ch); s.onMinute=prefs.getUShort(k,0); snprintf(k,sizeof(k),"sof%u",ch); s.offMinute=prefs.getUShort(k,0); return s; }
void Storage::setSchedule(uint8_t ch,const ChannelSchedule& s){ if(ch>=4)return; char k[12]; snprintf(k,sizeof(k),"se%u",ch); prefs.putBool(k,s.enabled); snprintf(k,sizeof(k),"son%u",ch); prefs.putUShort(k,s.onMinute); snprintf(k,sizeof(k),"sof%u",ch); prefs.putUShort(k,s.offMinute); }
ChannelTimer Storage::getTimer(uint8_t ch) { ChannelTimer t; if(ch>=4)return t; char k[12]; snprintf(k,sizeof(k),"ta%u",ch); t.active=prefs.getBool(k,false); snprintf(k,sizeof(k),"tt%u",ch); t.target=prefs.getBool(k,false); snprintf(k,sizeof(k),"tr%u",ch); t.remainingMs=prefs.getUInt(k,0); return t; }
void Storage::setTimer(uint8_t ch,const ChannelTimer& t){ if(ch>=4)return; char k[12]; snprintf(k,sizeof(k),"ta%u",ch); prefs.putBool(k,t.active); snprintf(k,sizeof(k),"tt%u",ch); prefs.putBool(k,t.target); snprintf(k,sizeof(k),"tr%u",ch); prefs.putUInt(k,t.remainingMs); }
void Storage::clearAll(){ prefs.clear(); for(uint8_t i=0;i<4;i++) relayState[i]=false; }
