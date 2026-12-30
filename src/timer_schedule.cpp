#include "timer_schedule.h"
#include "storage.h"
#include "relay.h"
#include "time_manager.h"
#include "activity_log.h"
#include "mqtt_manager.h"
#include <time.h>

TimerSchedule timerSchedule;

void TimerSchedule::begin() {
  const uint32_t now = millis();
  for (uint8_t i = 0; i < 4; i++) {
    ChannelTimer t = storage.getTimer(i);
    if (t.active && t.remainingMs > 0 && t.remainingMs <= 604800000UL) {
      // Timer hasil pemulihan ditahan sampai NTP valid. Tanpa RTC kita tidak
      // dapat menghitung durasi saat ESP32 kehilangan daya.
      timerStart[i] = now;
      lastPersistAt[i] = now;
      timerPaused[i] = true;
      timerWaitingForTime[i] = true;
    } else if (t.active) {
      ChannelTimer empty;
      storage.setTimer(i, empty);
      timerStart[i] = 0;
      lastPersistAt[i] = 0;
      timerPaused[i] = false;
      timerWaitingForTime[i] = false;
    }
  }
}

void TimerSchedule::startTimer(uint8_t ch, bool target, uint32_t durationMs) {
  if (ch >= 4 || durationMs == 0 || durationMs > 604800000UL) return;
  ChannelTimer t;
  t.active = true;
  t.target = target;
  t.remainingMs = durationMs;
  t.startedAt = millis();
  timerStart[ch] = millis();
  lastPersistAt[ch] = timerStart[ch];
  timerPaused[ch] = false; // Timer baru adalah durasi monotonic, bisa berjalan offline.
  timerWaitingForTime[ch] = false;
  scheduleApplied[ch] = false;
  storage.setTimer(ch, t);
  activityLog.add("TIMER", String("Timer CH")+String(ch+1)+" dimulai; target "+(target?"ON":"OFF")+", durasi "+String(durationMs/60000UL)+" menit");
  mqttManager.publishAutomationState();
}

bool TimerSchedule::pauseTimer(uint8_t ch) {
  if (ch >= 4) return false;
  ChannelTimer t = storage.getTimer(ch);
  if (!t.active || timerPaused[ch]) return false;
  const uint32_t elapsed = (uint32_t)(millis() - timerStart[ch]);
  if (elapsed >= t.remainingMs) return false;
  t.remainingMs -= elapsed;
  t.startedAt = millis();
  storage.setTimer(ch, t);
  timerStart[ch] = millis();
  lastPersistAt[ch] = timerStart[ch];
  timerPaused[ch] = true;
  timerWaitingForTime[ch] = false;
  activityLog.add("TIMER", String("Timer CH") + String(ch + 1) + " dijeda");
  mqttManager.publishAutomationState();
  return true;
}

bool TimerSchedule::resumeTimer(uint8_t ch) {
  if (ch >= 4) return false;
  ChannelTimer t = storage.getTimer(ch);
  if (!t.active || !timerPaused[ch] || t.remainingMs == 0) return false;
  timerStart[ch] = millis();
  lastPersistAt[ch] = timerStart[ch];
  timerPaused[ch] = false;
  timerWaitingForTime[ch] = false;
  activityLog.add("TIMER", String("Timer CH") + String(ch + 1) + " dilanjutkan");
  mqttManager.publishAutomationState();
  return true;
}

void TimerSchedule::cancelTimer(uint8_t ch) {
  if (ch >= 4) return;
  ChannelTimer t;
  storage.setTimer(ch, t);
  timerStart[ch] = 0;
  lastPersistAt[ch] = 0;
  timerPaused[ch] = false;
  timerWaitingForTime[ch] = false;
  scheduleApplied[ch] = false;
  mqttManager.publishAutomationState();
}

bool TimerSchedule::getTimerStatus(uint8_t ch, uint32_t &remainingMs) {
  if (ch >= 4) { remainingMs = 0; return false; }
  ChannelTimer t = storage.getTimer(ch);
  if (!t.active) { remainingMs = 0; return false; }
  if (timerPaused[ch]) { remainingMs = t.remainingMs; return true; }
  const uint32_t elapsed = (uint32_t)(millis() - timerStart[ch]);
  remainingMs = (elapsed >= t.remainingMs) ? 0 : (t.remainingMs - elapsed);
  return true;
}

bool TimerSchedule::isTimerPaused(uint8_t ch) const {
  return ch < 4 ? timerPaused[ch] : false;
}

bool TimerSchedule::getScheduleStatus(uint8_t ch) {
  if (ch >= 4) return false;
  return storage.getSchedule(ch).enabled;
}

bool TimerSchedule::getScheduleInfo(uint8_t ch, ChannelSchedule &schedule,
                                    bool &windowActive, uint16_t &minutesToChange,
                                    bool &nextOn) {
  if (ch >= 4) {
    schedule = ChannelSchedule(); windowActive = false;
    minutesToChange = 0; nextOn = false; return false;
  }
  schedule = storage.getSchedule(ch);
  windowActive = false; minutesToChange = 0; nextOn = false;
  if (!schedule.enabled) return true;

  struct tm ti;
  if (!timeManager.getLocalTm(ti)) return false;
  if (schedule.onMinute >= 1440 || schedule.offMinute >= 1440 ||
      schedule.onMinute == schedule.offMinute) return true;
  const uint16_t nowMinute = (uint16_t)(ti.tm_hour * 60 + ti.tm_min);
  if (schedule.onMinute < schedule.offMinute) {
    windowActive = (nowMinute >= schedule.onMinute && nowMinute < schedule.offMinute);
    if (windowActive) { minutesToChange = (uint16_t)(schedule.offMinute - nowMinute); nextOn = false; }
    else { minutesToChange = (uint16_t)((schedule.onMinute + 1440 - nowMinute) % 1440); nextOn = true; }
  } else {
    windowActive = (nowMinute >= schedule.onMinute || nowMinute < schedule.offMinute);
    if (windowActive) {
      minutesToChange = (nowMinute >= schedule.onMinute)
        ? (uint16_t)(1440 - nowMinute + schedule.offMinute)
        : (uint16_t)(schedule.offMinute - nowMinute);
      nextOn = false;
    } else {
      minutesToChange = (uint16_t)(schedule.onMinute - nowMinute);
      nextOn = true;
    }
  }
  return true;
}

void TimerSchedule::setSchedule(uint8_t ch, bool enabled, uint16_t onMinute, uint16_t offMinute) {
  if (ch >= 4 || onMinute >= 1440 || offMinute >= 1440) return;
  ChannelSchedule s;
  s.enabled = enabled;
  s.onMinute = onMinute;
  s.offMinute = offMinute;
  storage.setSchedule(ch, s);
  activityLog.add("JADWAL", String("Jadwal CH")+String(ch+1)+(enabled?" diaktifkan":" dinonaktifkan")+"; ON "+String(onMinute/60)+":"+(onMinute%60<10?"0":"")+String(onMinute%60)+"; OFF "+String(offMinute/60)+":"+(offMinute%60<10?"0":"")+String(offMinute%60));
  scheduleApplied[ch] = false;
  mqttManager.publishAutomationState();
}

void TimerSchedule::update() {
  const uint32_t now = millis();
  bool timerRunning[4] = {false, false, false, false};

  // Timer yang dipulihkan dari NVS ditahan sampai waktu NTP valid.
  // Timer baru tetap berjalan dengan millis(), termasuk ketika offline.
  for (uint8_t i = 0; i < 4; i++) {
    ChannelTimer t = storage.getTimer(i);
    if (!t.active) { timerPaused[i] = false; continue; }

    if (timerPaused[i]) {
      // Explicit user pause must remain paused. Only a timer held during boot
      // recovery may auto-resume after NTP becomes valid.
      if (!timerWaitingForTime[i]) {
        timerRunning[i] = true; // Prevent schedule from taking over this channel.
        continue;
      }
      if (!timeManager.isValid()) {
        timerRunning[i] = true;
        continue;
      }
      timerStart[i] = now;
      lastPersistAt[i] = now;
      timerPaused[i] = false;
      timerWaitingForTime[i] = false;
      activityLog.add("TIMER", String("Timer CH")+String(i+1)+" dilanjutkan setelah waktu valid");
      mqttManager.publishAutomationState();
    }

    const uint32_t elapsed = (uint32_t)(now - timerStart[i]);
    if (elapsed >= t.remainingMs) {
      activityLog.add("TIMER", String("Timer CH")+String(i+1)+" selesai");
      relay.setRelay(i, t.target, SRC_TIMER);
      cancelTimer(i);
    } else {
      timerRunning[i] = true;
      if ((uint32_t)(now - lastPersistAt[i]) >= 60000UL) {
        // Simpan sisa durasi per menit untuk membatasi penulisan NVS.
        t.remainingMs -= elapsed;
        t.startedAt = now;
        storage.setTimer(i, t);
        timerStart[i] = now;
        lastPersistAt[i] = now;
      }
    }
  }

  // Schedule hanya boleh memakai waktu yang sudah tervalidasi NTP pada boot ini.
  struct tm ti;
  if (!timeManager.getLocalTm(ti)) return;
  const int minuteOfDay = ti.tm_hour * 60 + ti.tm_min;
  const int minuteKey = ti.tm_yday * 1440 + minuteOfDay;
  const bool newMinute = (minuteKey != lastMinute);
  if (newMinute) lastMinute = minuteKey;

  for (uint8_t i = 0; i < 4; i++) {
    ChannelSchedule s = storage.getSchedule(i);
    if (!s.enabled || s.onMinute >= 1440 || s.offMinute >= 1440) {
      scheduleApplied[i] = false;
      continue;
    }
    if (timerRunning[i]) { scheduleApplied[i] = false; continue; }
    if (!newMinute && scheduleApplied[i]) continue;

    bool shouldBeOn = false;
    if (s.onMinute < s.offMinute) {
      shouldBeOn = (minuteOfDay >= s.onMinute && minuteOfDay < s.offMinute);
    } else if (s.onMinute > s.offMinute) {
      shouldBeOn = (minuteOfDay >= s.onMinute || minuteOfDay < s.offMinute);
    }

    if (!scheduleApplied[i] || scheduleState[i] != shouldBeOn) {
      relay.setRelay(i, shouldBeOn, SRC_SCHEDULE);
      scheduleState[i] = shouldBeOn;
      scheduleApplied[i] = true;
    }
  }
}
