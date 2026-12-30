#pragma once
#include <Arduino.h>
#include "storage.h"
class TimerSchedule { public: void begin(); void update(); void startTimer(uint8_t ch,bool target,uint32_t durationMs); void cancelTimer(uint8_t ch); bool pauseTimer(uint8_t ch); bool resumeTimer(uint8_t ch); bool getTimerStatus(uint8_t ch, uint32_t &remainingMs); bool isTimerPaused(uint8_t ch) const; bool getScheduleStatus(uint8_t ch); bool getScheduleInfo(uint8_t ch, ChannelSchedule &schedule, bool &windowActive, uint16_t &minutesToChange, bool &nextOn); void setSchedule(uint8_t ch,bool enabled,uint16_t onMinute,uint16_t offMinute); private: uint32_t timerStart[4]={0,0,0,0}; uint32_t lastPersistAt[4]={0,0,0,0}; bool timerPaused[4]={false,false,false,false}; bool timerWaitingForTime[4]={false,false,false,false}; bool scheduleApplied[4]={false,false,false,false}; bool scheduleState[4]={false,false,false,false}; int lastMinute=-1; };
extern TimerSchedule timerSchedule;
