#include "stopwatch_logic.h"

static bool          s_running = false;
static uint32_t      s_accumMs = 0;     // time gathered before the current run
static unsigned long s_startMs = 0;     // millis() when the current run began

static uint32_t s_lapTotals[SW_MAX_LAPS];   // oldest first
static int      s_lapCount = 0;

uint32_t sw_elapsedMs() {
  if (s_running) return s_accumMs + (uint32_t)(millis() - s_startMs);
  return s_accumMs;
}

void sw_start() {
  if (s_running) return;
  s_startMs = millis();
  s_running = true;
}

void sw_stop() {
  if (!s_running) return;
  s_accumMs += (uint32_t)(millis() - s_startMs);
  s_running = false;
}

void sw_toggle() {
  if (s_running) sw_stop();
  else sw_start();
}

void sw_reset() {
  s_running = false;
  s_accumMs = 0;
  s_lapCount = 0;
}

bool sw_isRunning() {
  return s_running;
}

bool sw_isActive() {
  return s_running || s_accumMs > 0;
}

bool sw_lap() {
  if (!s_running) return false;
  if (s_lapCount >= SW_MAX_LAPS) return false;
  s_lapTotals[s_lapCount++] = sw_elapsedMs();
  return true;
}

int sw_lapCount() {
  return s_lapCount;
}

// i = 0 is the newest lap
static int arrayIndex(int i) {
  return s_lapCount - 1 - i;
}

int sw_lapNumber(int i) {
  if (i < 0 || i >= s_lapCount) return 0;
  return arrayIndex(i) + 1;
}

uint32_t sw_lapTotal(int i) {
  if (i < 0 || i >= s_lapCount) return 0;
  return s_lapTotals[arrayIndex(i)];
}

uint32_t sw_lapSplit(int i) {
  if (i < 0 || i >= s_lapCount) return 0;
  int a = arrayIndex(i);
  uint32_t prev = (a == 0) ? 0 : s_lapTotals[a - 1];
  return s_lapTotals[a] - prev;
}
