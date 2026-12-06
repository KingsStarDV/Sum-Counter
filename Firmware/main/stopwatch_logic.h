#pragma once
#include <Arduino.h>

// =====================================================
//  stopwatch_logic.h : stopwatch that keeps running in the
//  background, even when you leave the stopwatch screen.
//  No init function needed.
// =====================================================

constexpr int SW_MAX_LAPS = 30;

void     sw_start();
void     sw_stop();
void     sw_toggle();               // start <-> stop
void     sw_reset();                // stop, zero the time, clear laps

bool     sw_isRunning();
bool     sw_isActive();             // running, or stopped with a non-zero time
uint32_t sw_elapsedMs();            // total time in milliseconds

// Laps (only recorded while running). Index 0 = newest lap.
bool     sw_lap();                  // false if not running or lap list is full
int      sw_lapCount();
int      sw_lapNumber(int i);       // 1, 2, 3 ... as shown to the user
uint32_t sw_lapSplit(int i);        // time of that lap alone
uint32_t sw_lapTotal(int i);        // total stopwatch time when the lap was taken
