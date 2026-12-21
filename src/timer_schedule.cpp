#include "timer_schedule.h"
#include "storage.h"
#include "relay.h"
#include <time.h>
TimerSchedule timerSchedule;
void TimerSchedule::begin(){
 const uint32_t now=millis();
 for(uint8_t i=0;i<4;i++){
  ChannelTimer t=storage.getTimer(i);
  if(t.active && t.remainingMs>0 && t.remainingMs<=604800000UL){
   // Resume from the last minute checkpoint; power-loss extension is bounded to about 60 seconds.
   timerStart[i]=now;
   lastPersistAt[i]=now;
  }else if(t.active){
   ChannelTimer empty; storage.setTimer(i,empty); timerStart[i]=0; lastPersistAt[i]=0;
  }
 }
}
void TimerSchedule::startTimer(uint8_t ch,bool target,uint32_t durationMs){
 if(ch>=4 || durationMs==0 || durationMs>604800000UL)return;
 ChannelTimer t; t.active=true;t.target=target;t.remainingMs=durationMs;t.startedAt=millis();
 timerStart[ch]=millis();lastPersistAt[ch]=timerStart[ch];scheduleApplied[ch]=false;storage.setTimer(ch,t);
}
void TimerSchedule::cancelTimer(uint8_t ch){
 if(ch>=4)return;
 ChannelTimer t;
 storage.setTimer(ch,t);
 timerStart[ch]=0;lastPersistAt[ch]=0;scheduleApplied[ch]=false;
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
 bool timerRunning[4]={false,false,false,false};

 // Timer memiliki prioritas lebih tinggi daripada jadwal harian.
 // Selama timer aktif, jadwal tidak boleh menimpa target timer.
 for(uint8_t i=0;i<4;i++){
  ChannelTimer t=storage.getTimer(i);
  if(t.active){
   const uint32_t elapsed=(uint32_t)(now-timerStart[i]);
   if(elapsed>=t.remainingMs){
    relay.setRelay(i,t.target,SRC_TIMER);
    cancelTimer(i);
   }else{
    timerRunning[i]=true;
    if((uint32_t)(now-lastPersistAt[i])>=60000UL){
     // Persist remaining time once per minute instead of writing NVS on every loop.
     t.remainingMs-=elapsed;
     t.startedAt=now;
     storage.setTimer(i,t);
     timerStart[i]=now;
     lastPersistAt[i]=now;
    }
   }
  }
 }

 // Jadwal membutuhkan waktu lokal yang valid dari NTP.
 struct tm ti;
 if(!getLocalTime(&ti,0))return;
 const int minuteOfDay=ti.tm_hour*60+ti.tm_min;
 const int minuteKey=ti.tm_yday*1440+minuteOfDay;
 const bool newMinute=(minuteKey!=lastMinute);
 if(newMinute)lastMinute=minuteKey;

 for(uint8_t i=0;i<4;i++){
  ChannelSchedule s=storage.getSchedule(i);
  if(!s.enabled || s.onMinute>=1440 || s.offMinute>=1440){
   scheduleApplied[i]=false;
   continue;
  }
  if(timerRunning[i]){scheduleApplied[i]=false;continue;} // Timer sedang mengambil alih channel ini.
  if(!newMinute && scheduleApplied[i])continue;

  // Tentukan kondisi ON untuk jadwal normal maupun melewati tengah malam.
  bool shouldBeOn=false;
  if(s.onMinute<s.offMinute){
   shouldBeOn=(minuteOfDay>=s.onMinute && minuteOfDay<s.offMinute);
  }else if(s.onMinute>s.offMinute){
   shouldBeOn=(minuteOfDay>=s.onMinute || minuteOfDay<s.offMinute);
  } // Jika jam ON dan OFF sama, jadwal dianggap tidak memiliki rentang aktif.

  // Terapkan saat boot/perubahan jadwal/pergantian menit, lalu hanya saat status berubah.
  if(!scheduleApplied[i] || scheduleState[i]!=shouldBeOn){
   relay.setRelay(i,shouldBeOn,SRC_SCHEDULE);
   scheduleState[i]=shouldBeOn;
   scheduleApplied[i]=true;
  }
 }
}
