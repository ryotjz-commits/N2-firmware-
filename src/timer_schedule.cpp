#include "timer_schedule.h"
#include "storage.h"
#include "relay.h"
#include <time.h>
TimerSchedule timerSchedule;
void TimerSchedule::begin(){ for(uint8_t i=0;i<4;i++){ ChannelTimer t=storage.getTimer(i); if(t.active){t.startedAt=millis();timerStart[i]=millis();storage.setTimer(i,t);} } }
void TimerSchedule::startTimer(uint8_t ch,bool target,uint32_t durationMs){ if(ch>=4)return; ChannelTimer t; t.active=true;t.target=target;t.remainingMs=durationMs;t.startedAt=millis();timerStart[ch]=millis();storage.setTimer(ch,t); }
void TimerSchedule::cancelTimer(uint8_t ch){
 if(ch>=4)return;
 ChannelTimer t;
 storage.setTimer(ch,t);
 timerStart[ch]=0;
}

bool TimerSchedule::getTimerStatus(uint8_t ch,uint32_t &remainingMs){
 if(ch>=4){remainingMs=0;return false;}
 ChannelTimer t=storage.getTimer(ch);
 if(!t.active){remainingMs=0;return false;}
 uint32_t elapsed=millis()-timerStart[ch];
 remainingMs=(elapsed>=t.remainingMs)?0:(t.remainingMs-elapsed);
 return true;
}

bool TimerSchedule::getScheduleStatus(uint8_t ch){
 if(ch>=4)return false;
 return storage.getSchedule(ch).enabled;
}
void TimerSchedule::setSchedule(uint8_t ch,bool enabled,uint16_t onMinute,uint16_t offMinute){if(ch>=4)return;ChannelSchedule s;s.enabled=enabled;s.onMinute=onMinute;s.offMinute=offMinute;storage.setSchedule(ch,s);scheduleApplied[ch]=false;}
void TimerSchedule::update(){uint32_t now=millis();for(uint8_t i=0;i<4;i++){ChannelTimer t=storage.getTimer(i);if(t.active && now-timerStart[i]>=t.remainingMs){relay.setRelay(i,t.target,SRC_TIMER);cancelTimer(i);}}
 struct tm ti; if(!getLocalTime(&ti,5))return; int minute=ti.tm_hour*60+ti.tm_min; if(minute==lastMinute)return; lastMinute=minute; for(uint8_t i=0;i<4;i++){ChannelSchedule s=storage.getSchedule(i);if(!s.enabled)continue; if(minute==s.onMinute)relay.setRelay(i,true,SRC_SCHEDULE); if(minute==s.offMinute)relay.setRelay(i,false,SRC_SCHEDULE);} }
