#include "timer_logic.h"

// If nobody dismisses the alarm, it stops by itself after this long.
static const unsigned long ALARM_AUTO_STOP_MS = 5UL * 60UL * 1000UL;

static TimerState    s_state = TIMER_IDLE;
static uint32_t      s_durationSec = 10UL * 60UL;   // default: 10 minutes
static unsigned long s_endMs = 0;                   // millis() when the countdown ends (RUNNING)
static uint32_t      s_pausedLeftMs = 0;            // time left (PAUSED)
static unsigned long s_alarmStartMs = 0;

void timer_init() {
  s_state = TIMER_IDLE;
}

TimerState timer_state() {
  return s_state;
}

bool timer_isActive() {
  return s_state != TIMER_IDLE;
}

bool timer_isAlarming() {
  return s_state == TIMER_ALARMING;
}

// Time left while running. The signed subtraction keeps this correct
// even when millis() wraps around after about 49 days.
static uint32_t runningLeftMs() {
  int32_t diff = (int32_t)(s_endMs - millis());
  return (diff > 0) ? (uint32_t)diff : 0;
}

uint32_t timer_remainingMs() {
  switch (s_state) {
    case TIMER_IDLE:     return s_durationSec * 1000UL;
    case TIMER_RUNNING:  return runningLeftMs();
    case TIMER_PAUSED:   return s_pausedLeftMs;
    case TIMER_ALARMING: return 0;
  }
  return 0;
}

float timer_fractionLeft() {
  if (s_durationSec == 0) return 0.0f;
  if (s_state == TIMER_IDLE) return 1.0f;
  float f = (float)timer_remainingMs() / (float)(s_durationSec * 1000UL);
  if (f < 0.0f) f = 0.0f;
  if (f > 1.0f) f = 1.0f;
  return f;
}

bool timer_setDuration(uint32_t seconds) {
  if (s_state != TIMER_IDLE) return false;
  if (seconds > TIMER_MAX_SECONDS) seconds = TIMER_MAX_SECONDS;
  s_durationSec = seconds;
  return true;
}

uint32_t timer_duration() {
  return s_durationSec;
}

bool timer_start() {
  if (s_state == TIMER_IDLE) {
    if (s_durationSec == 0) return false;
    s_endMs = millis() + s_durationSec * 1000UL;
    s_state = TIMER_RUNNING;
    return true;
  }
  if (s_state == TIMER_PAUSED) {
    s_endMs = millis() + s_pausedLeftMs;
    s_state = TIMER_RUNNING;
    return true;
  }
  return false;
}

void timer_pause() {
  if (s_state != TIMER_RUNNING) return;
  s_pausedLeftMs = runningLeftMs();
  s_state = TIMER_PAUSED;
}

void timer_reset() {
  s_state = TIMER_IDLE;
}

void timer_dismiss() {
  timer_reset();
}

void timer_toggle() {
  switch (s_state) {
    case TIMER_IDLE:     timer_start();   break;
    case TIMER_RUNNING:  timer_pause();   break;
    case TIMER_PAUSED:   timer_start();   break;
    case TIMER_ALARMING: timer_dismiss(); break;
  }
}

uint32_t timer_alarmElapsedMs() {
  if (s_state != TIMER_ALARMING) return 0;
  return (uint32_t)(millis() - s_alarmStartMs);
}

bool timer_update() {
  if (s_state == TIMER_RUNNING && runningLeftMs() == 0) {
    s_state = TIMER_ALARMING;
    s_alarmStartMs = millis();
    return true;                       // tells app.cpp the countdown just ended
  }

  if (s_state == TIMER_ALARMING &&
      (unsigned long)(millis() - s_alarmStartMs) > ALARM_AUTO_STOP_MS) {
    s_state = TIMER_IDLE;
  }
  return false;
}
