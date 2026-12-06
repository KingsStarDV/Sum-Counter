#pragma once
#include <Arduino.h>

// =====================================================
//  rtc_driver.h : the only file that talks to the DS1302
//  Other files use RtcTime and these functions, nothing else.
//  Do not call these from an interrupt handler.
// =====================================================

struct RtcTime {
  uint16_t year;     // 2000 to 2099
  uint8_t  month;    // 1 to 12
  uint8_t  day;      // 1 to 31
  uint8_t  hour;     // 0 to 23 (always 24h here; 12h display is done by the screens)
  uint8_t  minute;   // 0 to 59
  uint8_t  second;   // 0 to 59
  uint8_t  weekday;  // 0 = Sunday ... 6 = Saturday (calculated from the date)
};

// ---------- setup ----------
// Call once in setup(). If the chip was stopped or holds garbage
// (first power-up, dead backup battery), it loads a default time and
// starts the clock. Returns false only if the chip does not respond
// properly (wiring or hardware problem).
bool rtc_init();

// True if rtc_init() had to load the default time. The app can use this
// to show a "please set the time" message.
bool rtc_wasReset();

// ---------- read / write ----------
bool rtc_getTime(RtcTime &t);          // false = chip gave invalid data
bool rtc_setTime(const RtcTime &t);    // false = invalid input or chip not responding
bool rtc_isRunning();                  // false = clock-halt bit is set

// ---------- helpers (pure functions, no hardware) ----------
bool        rtc_isValid(const RtcTime &t);
uint8_t     rtc_daysInMonth(uint16_t year, uint8_t month);
uint8_t     rtc_calcWeekday(uint16_t year, uint8_t month, uint8_t day);
const char *rtc_weekdayName(uint8_t weekday);   // "Sun", "Mon", ...
const char *rtc_monthName(uint8_t month);       // "Jan", "Feb", ... (month 1 to 12)
