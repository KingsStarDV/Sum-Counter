#include "screen_clock.h"
#include "app.h"
#include "config.h"
#include "gfx.h"
#include "rtc_driver.h"
#include "settings_store.h"
#include "sum_store.h"
#include "stopwatch_logic.h"
#include "timer_logic.h"

// =====================================================
//  State copied from the other modules. A part of the
//  screen is redrawn only when its copy changes.
// =====================================================

static const char *WEEKDAYS[7] = { "Sunday", "Monday", "Tuesday", "Wednesday",
                                   "Thursday", "Friday", "Saturday" };

static RtcTime       s_t = { 2000, 1, 1, 0, 0, 0, 6 };
static bool          s_valid = false;          // false = RTC gave no valid time
static unsigned long s_lastPoll = 0;
static bool          s_fmt24 = false;
static int           s_counts[NUM_SUBJECTS];

static bool       s_swActive = false, s_swRunning = false;
static uint32_t   s_swSec = 0;
static TimerState s_tmState = TIMER_IDLE;
static uint32_t   s_tmSec = 0;

// which parts need repainting
static bool s_dStatus = true, s_dDate = true, s_dMain = true, s_dSec = true, s_dChips = true;

// =====================================================
//  Layout (calculated once in enter(), from the real font sizes)
// =====================================================

static const int STATUS_Y = 4;
static const int STATUS_H = 26;
static const int CHIP_H   = 48;
static const int CHIP_GAP = 8;

static int L_capM, L_capS, L_capXL, L_capLarge;
static int L_dateTop, L_timeTop, L_chipsY, L_chipW;
static int L_x0, L_cellW, L_colonW, L_mainW;
static int L_secX, L_secCell, L_secTop;
static int L_rowX, L_rowW;

static void computeLayout() {
  L_capS     = gfx_capHeight(FONT_SMALL);
  L_capM     = gfx_capHeight(FONT_MEDIUM);
  L_capLarge = gfx_capHeight(FONT_LARGE);
  L_capXL    = gfx_capHeight(FONT_XLARGE, 2);

  L_dateTop = 44;
  L_chipsY  = TFT_HEIGHT - 8 - CHIP_H;
  L_chipW   = (TFT_WIDTH - 20 - 2 * CHIP_GAP) / 3;

  // time block: HH:MM (big) + a column for seconds and AM/PM
  L_cellW  = gfx_textWidth("0", FONT_XLARGE, 2) + 6;
  L_colonW = gfx_textWidth(":", FONT_XLARGE, 2) + 14;
  L_mainW  = 4 * L_cellW + L_colonW;

  L_secCell = gfx_textWidth("0", FONT_LARGE) + 4;
  int apW   = gfx_textWidth("AM", FONT_SMALL);
  int rightW = (2 * L_secCell > apW) ? 2 * L_secCell : apW;
  int gap   = 10;
  int total = L_mainW + gap + rightW;

  L_x0 = (TFT_WIDTH - total) / 2;
  if (L_x0 < 2) L_x0 = 2;
  L_secX = L_x0 + L_mainW + gap;

  // centre the time block between the date and the counters
  int areaTop    = L_dateTop + L_capM + 12;
  int areaBottom = L_chipsY - 6;
  L_timeTop = areaTop + (areaBottom - areaTop - L_capXL) / 2;
  L_secTop  = L_timeTop + L_capXL - L_capLarge;     // seconds sit on the same baseline

  L_rowX = (L_x0 > 8) ? L_x0 - 8 : 0;
  L_rowW = total + 16;
  if (L_rowX + L_rowW > TFT_WIDTH) L_rowW = TFT_WIDTH - L_rowX;
}

// =====================================================
//  Small helpers
// =====================================================

// Repaints the background gradient over a rectangle so it matches the
// full-screen gradient exactly. Used before drawing over an old value.
static void restoreBg(int x, int y, int w, int h) {
  for (int i = 0; i < h; i++) {
    int yy = y + i;
    if (yy < 0 || yy >= TFT_HEIGHT) continue;
    uint8_t t = (uint8_t)((yy * 255) / (TFT_HEIGHT - 1));
    gfx_hLine(x, yy, w, gfx_blend(COL_BG, COL_BG2, t));
  }
}

// restore the background, draw one part, and tell app which area to send
static void repaint(int x, int y, int w, int h, void (*drawFn)()) {
  restoreBg(x, y, w, h);
  drawFn();
  app_flushRegion(x, y, w, h);
}

static void drawChar(char c, int cx, int top, GfxFontId font, uint16_t color, uint8_t scale) {
  if (c == ' ') return;
  char b[2] = { c, '\0' };
  gfx_text(b, cx, top, font, color, TEXT_CENTER, scale);
}

static void formatDuration(char *buf, size_t n, uint32_t secs) {
  uint32_t h = secs / 3600UL;
  uint32_t m = (secs / 60UL) % 60UL;
  uint32_t s = secs % 60UL;
  if (h > 0) snprintf(buf, n, "%lu:%02lu:%02lu", (unsigned long)h, (unsigned long)m, (unsigned long)s);
  else       snprintf(buf, n, "%02lu:%02lu", (unsigned long)m, (unsigned long)s);
}

// =====================================================
//  Drawing the individual parts
// =====================================================

static void drawStatus() {
  const int cy = STATUS_Y + STATUS_H / 2;
  char buf[16];

  if (s_swActive) {
    uint16_t c = s_swRunning ? COL_GOOD : COL_WARN;
    gfx_drawIcon(ICON_STOPWATCH, 20, cy, 20, c);
    formatDuration(buf, sizeof(buf), s_swSec);
    gfx_text(buf, 36, cy - L_capS / 2, FONT_SMALL, c);
  }

  if (s_tmState != TIMER_IDLE) {
    uint16_t c = COL_ACCENT;
    if (s_tmState == TIMER_PAUSED)   c = COL_WARN;
    if (s_tmState == TIMER_ALARMING) c = COL_BAD;
    gfx_drawIcon(ICON_TIMER, TFT_WIDTH - 20, cy, 20, c);
    if (s_tmState == TIMER_ALARMING) strcpy(buf, "Done");
    else formatDuration(buf, sizeof(buf), s_tmSec);
    gfx_text(buf, TFT_WIDTH - 36, cy - L_capS / 2, FONT_SMALL, c, TEXT_RIGHT);
  }
}

static void drawDate() {
  if (!s_valid) {
    gfx_text("RTC not responding", TFT_WIDTH / 2, L_dateTop + (L_capM - L_capS) / 2,
             FONT_SMALL, COL_BAD, TEXT_CENTER);
    return;
  }

  char date[20];
  snprintf(date, sizeof(date), "%02d %s %u", s_t.day, rtc_monthName(s_t.month), s_t.year);

  const char *wd = WEEKDAYS[s_t.weekday % 7];
  int wW = gfx_textWidth(wd, FONT_MEDIUM);
  int dW = gfx_textWidth(date, FONT_SMALL);
  int x  = (TFT_WIDTH - (wW + 12 + dW)) / 2;

  gfx_text(wd,   x,           L_dateTop,                     FONT_MEDIUM, COL_ACCENT);
  gfx_text(date, x + wW + 12, L_dateTop + L_capM - L_capS,   FONT_SMALL,  COL_TEXT_DIM);   // same baseline
}

static void drawSeconds() {
  char c0 = '-', c1 = '-';
  if (s_valid) { c0 = '0' + s_t.second / 10; c1 = '0' + s_t.second % 10; }
  drawChar(c0, L_secX + L_secCell / 2,     L_secTop, FONT_LARGE, COL_ACCENT, 1);
  drawChar(c1, L_secX + L_secCell * 3 / 2, L_secTop, FONT_LARGE, COL_ACCENT, 1);
}

static void drawTimeRow() {
  bool use24 = settings_use24h();
  char d[4] = { '-', '-', '-', '-' };

  if (s_valid) {
    uint8_t h = settings_displayHour(s_t.hour);
    d[0] = (h >= 10 || use24) ? (char)('0' + h / 10) : ' ';   // 12h mode: no leading zero
    d[1] = '0' + h % 10;
    d[2] = '0' + s_t.minute / 10;
    d[3] = '0' + s_t.minute % 10;
  }

  int cx[4];
  cx[0] = L_x0 + L_cellW / 2;
  cx[1] = L_x0 + L_cellW * 3 / 2;
  int colonCx = L_x0 + 2 * L_cellW + L_colonW / 2;
  cx[2] = L_x0 + 2 * L_cellW + L_colonW + L_cellW / 2;
  cx[3] = L_x0 + 2 * L_cellW + L_colonW + L_cellW * 3 / 2;

  for (int i = 0; i < 4; i++) drawChar(d[i], cx[i], L_timeTop, FONT_XLARGE, COL_TEXT, 2);
  drawChar(':', colonCx, L_timeTop, FONT_XLARGE, COL_ACCENT, 2);

  if (s_valid) {
    const char *ap = settings_ampm(s_t.hour);
    if (ap[0] != '\0') gfx_text(ap, L_secX, L_timeTop, FONT_SMALL, COL_TEXT_DIM);
  }

  drawSeconds();
}

static void drawChips() {
  for (int i = 0; i < NUM_SUBJECTS; i++) {
    int x = 10 + i * (L_chipW + CHIP_GAP);
    gfx_drawCounterChip(x, L_chipsY, L_chipW, CHIP_H,
                        sum_subjectShort(i), s_counts[i], gfx_subjectColor(i));
  }
}

// =====================================================
//  Reading the other modules (sets the "dirty" flags)
// =====================================================

static void pollRtc() {
  RtcTime t;
  bool ok = rtc_getTime(t);

  if (ok) {
    if (!s_valid) {
      s_dMain = s_dDate = s_dChips = true;           // time just became available
    } else {
      if (t.hour != s_t.hour || t.minute != s_t.minute) s_dMain = true;
      else if (t.second != s_t.second)                  s_dSec = true;
      if (t.day != s_t.day || t.month != s_t.month || t.year != s_t.year) s_dDate = true;
    }
    s_t = t;
    s_valid = true;
  } else if (s_valid) {
    s_valid = false;                                  // RTC stopped answering
    s_dMain = s_dDate = true;
  }
}

static void pollOthers() {
  // 12h / 24h changed in settings
  bool f = settings_use24h();
  if (f != s_fmt24) { s_fmt24 = f; s_dMain = true; }

  // today's sum counts (only meaningful when we know today's date)
  if (s_valid) {
    for (int i = 0; i < NUM_SUBJECTS; i++) {
      int c = sum_countToday(i, s_t);
      if (c != s_counts[i]) { s_counts[i] = c; s_dChips = true; }
    }
  }

  // stopwatch and timer indicators
  bool      swA = sw_isActive();
  bool      swR = sw_isRunning();
  uint32_t  swS = sw_elapsedMs() / 1000UL;
  TimerState ts = timer_state();
  uint32_t  tS  = (timer_remainingMs() + 999UL) / 1000UL;   // round up, like a real countdown

  if (swA != s_swActive || swR != s_swRunning || (swA && swS != s_swSec) ||
      ts != s_tmState || (ts != TIMER_IDLE && tS != s_tmSec)) {
    s_dStatus = true;
  }
  s_swActive = swA;  s_swRunning = swR;  s_swSec = swS;
  s_tmState  = ts;   s_tmSec = tS;
}

// =====================================================
//  The screen contract
// =====================================================

void screen_clock_enter() {
  computeLayout();

  // start from scratch so the first draw is correct
  s_valid = false;
  for (int i = 0; i < NUM_SUBJECTS; i++) s_counts[i] = 0;
  s_fmt24 = settings_use24h();
  s_lastPoll = millis();
  pollRtc();
  pollOthers();

  s_dStatus = s_dDate = s_dMain = s_dSec = s_dChips = true;
}

void screen_clock_leave() {
}

bool screen_clock_update() {
  unsigned long now = millis();
  if (now - s_lastPoll >= CLOCK_REFRESH_MS) {
    s_lastPoll = now;
    pollRtc();
  }
  pollOthers();
  return s_dStatus || s_dDate || s_dMain || s_dSec || s_dChips;
}

void screen_clock_draw(bool full) {
  if (full) {
    gfx_drawBackground();
    drawStatus();
    drawDate();
    drawTimeRow();
    drawChips();
  } else {
    if (s_dStatus) repaint(0, STATUS_Y, TFT_WIDTH, STATUS_H, drawStatus);
    if (s_dDate)   repaint(0, L_dateTop - 6, TFT_WIDTH, L_capM + 18, drawDate);

    if (s_dMain) {
      repaint(L_rowX, L_timeTop - 6, L_rowW, L_capXL + 12, drawTimeRow);   // includes seconds
    } else if (s_dSec) {
      repaint(L_secX - 2, L_secTop - 4, 2 * L_secCell + 4, L_capLarge + 8, drawSeconds);
    }

    if (s_dChips) repaint(0, L_chipsY - 4, TFT_WIDTH, CHIP_H + 8, drawChips);
  }

  s_dStatus = s_dDate = s_dMain = s_dSec = s_dChips = false;
}

bool screen_clock_handleEvent(InputEvent e) {
  if (e == EVT_ENC_PRESS) {
    app_goto(SCREEN_MENU);
    return true;
  }
  return false;     // knob turns, SW4 etc. do nothing here
}
