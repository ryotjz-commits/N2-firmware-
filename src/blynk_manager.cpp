#include "blynk_manager.h"
#include "config.h"
#include "storage.h"
#include "relay.h"
#include "wifi_manager.h"
// Blynk 1.4.0 mewajibkan kedua macro ini tersedia saat kompilasi.
// Auth Token tetap dibaca dinamis dari Preferences saat runtime.
// ID dan nama template Blynk adalah metadata compile-time pada library Blynk.
#ifndef BLYNK_TEMPLATE_ID
#define BLYNK_TEMPLATE_ID "TMPL_N2_IOT_RUNTIME"
#endif
#ifndef BLYNK_TEMPLATE_NAME
#define BLYNK_TEMPLATE_NAME "N2 IOT"
#endif
#define BLYNK_PRINT Serial
#include <BlynkSimpleEsp32.h>
BlynkManagerN2 blynkManager;
void BlynkManagerN2::begin(){ String token=storage.getString("blynk_token"); if(token.length()){Blynk.config(token.c_str()); configured=true;} }
void BlynkManagerN2::update(){ if(!configured){String t=storage.getString("blynk_token"); if(t.length()){Blynk.config(t.c_str());configured=true;}} if(configured && wifiManager.connected()){ if(!Blynk.connected() && millis()-lastTry>BLYNK_RETRY_MS){Blynk.connect(100);lastTry=millis();} if(Blynk.connected())Blynk.run();} }
void BlynkManagerN2::syncRelay(uint8_t ch,bool state){ if(ch<4 && Blynk.connected()) Blynk.virtualWrite(BLYNK_VPINS[ch],state?1:0); }
void BlynkManagerN2::connectedSync(){ for(uint8_t i=0;i<4;i++) Blynk.virtualWrite(BLYNK_VPINS[i],relay.getRelay(i)?1:0); }
BLYNK_CONNECTED(){ blynkManager.connectedSync(); }
BLYNK_WRITE(V1){ relay.setRelay(0,param.asInt()!=0,SRC_BLYNK); }
BLYNK_WRITE(V2){ relay.setRelay(1,param.asInt()!=0,SRC_BLYNK); }
BLYNK_WRITE(V3){ relay.setRelay(2,param.asInt()!=0,SRC_BLYNK); }
BLYNK_WRITE(V4){ relay.setRelay(3,param.asInt()!=0,SRC_BLYNK); }
