#pragma once
#include <Arduino.h>

// =====================================================
//  timer_logic.h : countdown timer that keeps running in the
//  background. app.cpp calls timer_init() and timer_update().
// =====================================================

enum TimerState : uint8_t {
  TIMER_IDLE,       // not started; shows the chosen duration
  TIMER_RUNNING,
  TIMER_PAUSED,
  TIMER_ALARMING    // countdown finished, waiting to be dismissed
};

constexpr uint32_t TIMER_MAX_SECONDS = 99UL * 3600UL + 59UL * 60UL + 59UL;   // 99:59:59

// ---------- called by app.cpp ----------
void timer_init();
bool timer_update();        // call every loop; returns true ONCE when the countdown ends
bool timer_isAlarming();

// ---------- called by screen_timer ----------
TimerState timer_state();
bool       timer_isActive();             // running, paused or alarming

bool       timer_setDuration(uint32_t seconds);   // only allowed while IDLE; clamps to the maximum
uint32_t   timer_duration();                      // chosen duration in seconds

bool       timer_start();                // IDLE (duration > 0) -> RUNNING, or PAUSED -> RUNNING
void       timer_pause();                // RUNNING -> PAUSED
void       timer_toggle();               // idle: start, running: pause, paused: resume, alarming: dismiss
void       timer_reset();                // back to IDLE, keeps the chosen duration
void       timer_dismiss();              // stops the alarm (same as reset)

uint32_t   timer_remainingMs();          // time left (IDLE: the full duration)
float      timer_fractionLeft();         // 1.0 = full, 0.0 = finished (for the progress ring)
uint32_t   timer_alarmElapsedMs();       // how long the alarm has been going (for flashing)
