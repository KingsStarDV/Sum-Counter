#include "rtc_driver.h"
#include "config.h"

// ---------- DS1302 commands ----------
static const uint8_t CMD_BURST_WRITE   = 0xBE;   // write all 8 clock registers
static const uint8_t CMD_BURST_READ    = 0xBF;   // read all 8 clock registers
static const uint8_t CMD_CONTROL_WRITE = 0x8E;   // control register (write protect)

// ---------- timing (microseconds) ----------
// The DS1302 has no minimum clock speed, and these are safe even at 2V supply.
static const unsigned int SETUP_US = 4;   // after raising RST
static const unsigned int HALF_US  = 2;   // half a clock period

// ---------- default time loaded when the chip is blank ----------
static const RtcTime DEFAULT_TIME = { 2026, 1, 1, 12, 0, 0, 0 };

static bool s_wasReset = false;

// =====================================================
//  Low level: bit-banging the 3-wire interface
// =====================================================

static void beginTransfer() {
  digitalWrite(PIN_RTC_CLK, LOW);
  pinMode(PIN_RTC_DAT, OUTPUT);
  digitalWrite(PIN_RTC_DAT, LOW);
  digitalWrite(PIN_RTC_RST, HIGH);        // RST high = chip selected
  delayMicroseconds(SETUP_US);
}

static void endTransfer() {
  digitalWrite(PIN_RTC_RST, LOW);         // RST low = chip released
  pinMode(PIN_RTC_DAT, OUTPUT);
  digitalWrite(PIN_RTC_DAT, LOW);
  digitalWrite(PIN_RTC_CLK, LOW);
  delayMicroseconds(SETUP_US);
}

// Sends one byte, least significant bit first.
static void writeByte(uint8_t value) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(PIN_RTC_DAT, (value >> i) & 1);
    delayMicroseconds(HALF_US);
    digitalWrite(PIN_RTC_CLK, HIGH);
    delayMicroseconds(HALF_US);
    digitalWrite(PIN_RTC_CLK, LOW);
    delayMicroseconds(HALF_US);
  }
}

// Sends the command byte. For a READ command the chip starts driving the
// data line right after the 8th clock, so we release the line at that moment.
static void sendCommand(uint8_t cmd) {
  bool isRead = (cmd & 0x01) != 0;
  for (int i = 0; i < 8; i++) {
    digitalWrite(PIN_RTC_DAT, (cmd >> i) & 1);
    delayMicroseconds(HALF_US);
    digitalWrite(PIN_RTC_CLK, HIGH);
    delayMicroseconds(HALF_US);
    if (isRead && i == 7) {
      // pull-down means a disconnected chip reads as 0x00 (which is
      // rejected as invalid) instead of random noise
      pinMode(PIN_RTC_DAT, INPUT_PULLDOWN);
    }
    digitalWrite(PIN_RTC_CLK, LOW);
    delayMicroseconds(HALF_US);
  }
}

// Reads one byte, least significant bit first.
static uint8_t readByte() {
  uint8_t value = 0;
  for (int i = 0; i < 8; i++) {
    if (digitalRead(PIN_RTC_DAT)) value |= (1 << i);
    digitalWrite(PIN_RTC_CLK, HIGH);
    delayMicroseconds(HALF_US);
    digitalWrite(PIN_RTC_CLK, LOW);
    delayMicroseconds(HALF_US);
  }
  return value;
}

static void writeRegister(uint8_t writeCmd, uint8_t value) {
  beginTransfer();
  sendCommand(writeCmd);
  writeByte(value);
  endTransfer();
}

// Reads all 8 clock registers in one go:
// raw[0]=seconds [1]=minutes [2]=hours [3]=date [4]=month [5]=day-of-week [6]=year [7]=control
static void readBurst(uint8_t raw[8]) {
  beginTransfer();
  sendCommand(CMD_BURST_READ);
  for (int i = 0; i < 8; i++) raw[i] = readByte();
  endTransfer();
}

// =====================================================
//  BCD helpers (the chip stores numbers as BCD: 0x59 means 59)
// =====================================================

static bool isBcd(uint8_t b) {
  return ((b & 0x0F) <= 9) && ((b >> 4) <= 9);
}

static uint8_t fromBcd(uint8_t b) {
  return (uint8_t)(((b >> 4) * 10) + (b & 0x0F));
}

static uint8_t toBcd(uint8_t v) {
  return (uint8_t)(((v / 10) << 4) | (v % 10));
}

// =====================================================
//  Pure helpers (no hardware)
// =====================================================

static bool isLeapYear(uint16_t y) {
  return ((y % 4 == 0) && (y % 100 != 0)) || (y % 400 == 0);
}

uint8_t rtc_daysInMonth(uint16_t year, uint8_t month) {
  static const uint8_t days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  if (month < 1 || month > 12) return 31;
  if (month == 2 && isLeapYear(year)) return 29;
  return days[month - 1];
}

// 0 = Sunday ... 6 = Saturday (Sakamoto's method)
uint8_t rtc_calcWeekday(uint16_t year, uint8_t month, uint8_t day) {
  static const uint8_t t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
  if (month < 1 || month > 12) return 0;
  int y = year;
  if (month < 3) y -= 1;
  return (uint8_t)((y + y / 4 - y / 100 + y / 400 + t[month - 1] + day) % 7);
}

const char *rtc_weekdayName(uint8_t weekday) {
  static const char *names[7] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
  return names[weekday % 7];
}

const char *rtc_monthName(uint8_t month) {
  static const char *names[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                   "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
  if (month < 1 || month > 12) return "???";
  return names[month - 1];
}

bool rtc_isValid(const RtcTime &t) {
  if (t.year < 2000 || t.year > 2099) return false;
  if (t.month < 1 || t.month > 12)    return false;
  if (t.day < 1 || t.day > rtc_daysInMonth(t.year, t.month)) return false;
  if (t.hour > 23 || t.minute > 59 || t.second > 59) return false;
  return true;
}

// =====================================================
//  Public functions
// =====================================================

bool rtc_isRunning() {
  uint8_t raw[8];
  readBurst(raw);
  return (raw[0] & 0x80) == 0;   // bit 7 of seconds = clock halt flag
}

bool rtc_getTime(RtcTime &t) {
  uint8_t raw[8];
  readBurst(raw);

  // every field must be a legal BCD number, otherwise the chip is
  // not answering properly (loose wire, no power, blank chip)
  uint8_t sec = raw[0] & 0x7F;      // strip the clock-halt bit
  uint8_t min = raw[1];
  uint8_t hrs = raw[2];
  uint8_t day = raw[3];
  uint8_t mon = raw[4];
  uint8_t yr  = raw[6];

  if (!isBcd(sec) || !isBcd(min) || !isBcd(day) || !isBcd(mon) || !isBcd(yr)) return false;

  uint8_t hour;
  if (hrs & 0x80) {
    // chip is in 12-hour mode (we never set this, but handle it anyway)
    uint8_t h12 = hrs & 0x1F;
    if (!isBcd(h12)) return false;
    h12 = fromBcd(h12);
    if (h12 < 1 || h12 > 12) return false;
    bool pm = (hrs & 0x20) != 0;
    hour = h12 % 12;
    if (pm) hour += 12;
  } else {
    uint8_t h24 = hrs & 0x3F;
    if (!isBcd(h24)) return false;
    hour = fromBcd(h24);
  }

  RtcTime r;
  r.year   = 2000 + fromBcd(yr);
  r.month  = fromBcd(mon);
  r.day    = fromBcd(day);
  r.hour   = hour;
  r.minute = fromBcd(min);
  r.second = fromBcd(sec);
  r.weekday = 0;

  if (!rtc_isValid(r)) return false;
  r.weekday = rtc_calcWeekday(r.year, r.month, r.day);

  t = r;
  return true;
}

bool rtc_setTime(const RtcTime &t) {
  if (!rtc_isValid(t)) return false;

  // 1. turn off write protection (control register bit 7)
  writeRegister(CMD_CONTROL_WRITE, 0x00);

  // 2. write all 8 registers in one burst
  beginTransfer();
  sendCommand(CMD_BURST_WRITE);
  writeByte(toBcd(t.second) & 0x7F);                       // clock-halt bit = 0 -> clock runs
  writeByte(toBcd(t.minute));
  writeByte(toBcd(t.hour));                                // bit 7 = 0 -> 24 hour mode
  writeByte(toBcd(t.day));
  writeByte(toBcd(t.month));
  writeByte(toBcd(rtc_calcWeekday(t.year, t.month, t.day) + 1));   // chip uses 1 to 7
  writeByte(toBcd((uint8_t)(t.year - 2000)));
  writeByte(0x80);                                         // control: write protect back ON
  endTransfer();

  // 3. read back to confirm the chip is really there and running
  RtcTime check;
  return rtc_getTime(check) && rtc_isRunning();
}

bool rtc_init() {
  pinMode(PIN_RTC_CLK, OUTPUT);
  pinMode(PIN_RTC_RST, OUTPUT);
  pinMode(PIN_RTC_DAT, OUTPUT);
  digitalWrite(PIN_RTC_CLK, LOW);
  digitalWrite(PIN_RTC_RST, LOW);
  digitalWrite(PIN_RTC_DAT, LOW);
  delay(2);

  s_wasReset = false;

  RtcTime t;
  bool ok = rtc_getTime(t) && rtc_isRunning();
  if (ok) return true;

  // blank, halted, or garbage: load the default time and start the clock
  s_wasReset = true;
  return rtc_setTime(DEFAULT_TIME);
}

bool rtc_wasReset() {
  return s_wasReset;
}
