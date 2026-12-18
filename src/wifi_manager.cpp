#include "wifi_manager.h"
#include "config.h"
#include "storage.h"
#include <time.h>
WiFiManagerN2 wifiManager;
void WiFiManagerN2::begin(){ WiFi.mode(WIFI_AP_STA); WiFi.softAPConfig(IPAddress(192,168,4,1),IPAddress(192,168,4,1),IPAddress(255,255,255,0)); WiFi.softAP(AP_SSID,AP_PASSWORD); String ssid=storage.getString("wifi_ssid"); if(ssid.length()){ WiFi.begin(ssid.c_str(),storage.getString("wifi_pass").c_str()); lastTry=millis(); } }
void WiFiManagerN2::update(){ if(WiFi.status()==WL_CONNECTED){ static bool configured=false; if(!configured){configTime(GMT_OFFSET_SEC,DAYLIGHT_OFFSET_SEC,NTP_SERVER); configured=true;} return;} if(millis()-lastTry>WIFI_RETRY_MS){ String s=storage.getString("wifi_ssid"); if(s.length()){WiFi.begin(s.c_str(),storage.getString("wifi_pass").c_str());} lastTry=millis();} }
bool WiFiManagerN2::connected() const { return WiFi.status()==WL_CONNECTED; }
String WiFiManagerN2::scanJson(){ int n=WiFi.scanNetworks(false,true); String out="["; for(int i=0;i<n;i++){if(i)out+=","; out+="{\"ssid\":\""; String s=WiFi.SSID(i); s.replace("\\","\\\\"); s.replace("\"","\\\""); out+=s+"\",\"rssi\":"+String(WiFi.RSSI(i))+"}";} out+="]"; WiFi.scanDelete(); return out; }
