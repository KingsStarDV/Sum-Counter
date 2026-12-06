#pragma once
#include <Arduino.h>
#include "config.h"
#include "rtc_driver.h"

// =====================================================
//  sum_store.h : sum counter (Maths / Physics / Chemistry)
//
//  History is stored as one record per DAY, holding a count
//  for each subject. Saved to flash a few seconds after the
//  last change, so rapid counting does not wear the flash.
// =====================================================

constexpr int SUM_MAX_COUNT = 9999;     // per subject, per day

struct SumDay {
  uint16_t year;
  uint8_t  month;
  uint8_t  day;
  uint16_t count[NUM_SUBJECTS];         // 0 = Maths, 1 = Physics, 2 = Chemistry
};

// ---------- called by app.cpp ----------
void sum_init();
void sum_update();                                  // call every loop (delayed save)
int  sum_add(int subject, const RtcTime &when);     // +1, returns today's total for that subject
const char *sum_subjectName(int subject);           // "Maths", "Physics", "Chemistry"

// ---------- for screen_sums ----------
const char *sum_subjectShort(int subject);          // "MATH", "PHY", "CHEM"
int      sum_countToday(int subject, const RtcTime &today);
uint32_t sum_total(int subject);                    // all days added together

// History. Index 0 = newest day.
int  sum_dayCount();
bool sum_getDay(int i, SumDay &out);
bool sum_setCount(int i, int subject, int value);   // edit one number (clamped 0 to SUM_MAX_COUNT)
bool sum_deleteDay(int i);
void sum_clearAll();

// Force an immediate save. Call before rebooting into flash mode.
void sum_flush();
