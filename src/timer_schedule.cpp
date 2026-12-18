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

bool TimerSchedule::getScheduleInfo(uint8_t ch, ChannelSchedule &schedule, bool &windowActive, uint16_t &minutesToChange, bool &nextOn){
 if(ch>=4){schedule=ChannelSchedule();windowActive=false;minutesToChange=0;nextOn=false;return false;}
 schedule=storage.getSchedule(ch);
 windowActive=false;minutesToChange=0;nextOn=false;
 if(!schedule.enabled || schedule.onMinute>=1440 || schedule.offMinute>=1440 || schedule.onMinute==schedule.offMinute)return true;
 struct tm ti;
 if(!getLocalTime(&ti,0))return false;
 uint16_t nowMinute=(uint16_t)(ti.tm_hour*60+ti.tm_min);
 if(schedule.onMinute<schedule.offMinute){
  windowActive=(nowMinute>=schedule.onMinute && nowMinute<schedule.offMinute);
  if(windowActive){minutesToChange=(uint16_t)(schedule.offMinute-nowMinute);nextOn=false;}
  else {minutesToChange=(uint16_t)((schedule.onMinute+1440-nowMinute)%1440);nextOn=true;}
 }else{
  windowActive=(nowMinute>=schedule.onMinute || nowMinute<schedule.offMinute);
  if(windowActive){
   minutesToChange=(nowMinute>=schedule.onMinute)?(uint16_t)(1440-nowMinute+schedule.offMinute):(uint16_t)(schedule.offMinute-nowMinute);
   nextOn=false;
  }else{minutesToChange=(uint16_t)(schedule.onMinute-nowMinute);nextOn=true;}
 }
 return true;
}
void TimerSchedule::setSchedule(uint8_t ch,bool enabled,uint16_t onMinute,uint16_t offMinute){
 if(ch>=4 || onMinute>=1440 || offMinute>=1440)return;
 ChannelSchedule s;
 s.enabled=enabled;
 s.onMinute=onMinute;
 s.offMinute=offMinute;
 storage.setSchedule(ch,s);
 scheduleApplied[ch]=false;
}

void TimerSchedule::update(){
 const uint32_t now=millis();

 // Timer tetap diproses independen dari jadwal harian.
 for(uint8_t i=0;i<4;i++){
  ChannelTimer t=storage.getTimer(i);
  if(t.active && (uint32_t)(now-timerStart[i])>=t.remainingMs){
   relay.setRelay(i,t.target,SRC_TIMER);
   cancelTimer(i);
  }
 }

 // Jadwal membutuhkan waktu lokal yang valid dari NTP.
 struct tm ti;
 if(!getLocalTime(&ti,100))return;
 const int minuteOfDay=ti.tm_hour*60+ti.tm_min;
 const int minuteKey=ti.tm_yday*1440+minuteOfDay;
 if(minuteKey==lastMinute)return;
 lastMinute=minuteKey;

 for(uint8_t i=0;i<4;i++){
  ChannelSchedule s=storage.getSchedule(i);
  if(!s.enabled)continue;
  if(s.onMinute>=1440 || s.offMinute>=1440)continue;

  // Tentukan kondisi ON untuk jadwal normal maupun melewati tengah malam.
  bool shouldBeOn=false;
  if(s.onMinute<s.offMinute){
   shouldBeOn=(minuteOfDay>=s.onMinute && minuteOfDay<s.offMinute);
  }else if(s.onMinute>s.offMinute){
   shouldBeOn=(minuteOfDay>=s.onMinute || minuteOfDay<s.offMinute);
  } // Jika jam ON dan OFF sama, jadwal dianggap tidak memiliki rentang aktif.

  // Terapkan sekali saat boot/perubahan jadwal, lalu hanya saat status berubah.
  if(!scheduleApplied[i] || scheduleState[i]!=shouldBeOn){
   relay.setRelay(i,shouldBeOn,SRC_SCHEDULE);
   scheduleState[i]=shouldBeOn;
   scheduleApplied[i]=true;
  }
 }
}
