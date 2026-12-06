#include "app.h"
#include "config.h"
#include "gfx.h"
#include "input.h"
#include "rtc_driver.h"
#include "timer_logic.h"
#include "sum_store.h"
#include "settings_store.h"

#include "screen_clock.h"
#include "screen_menu.h"
#include "screen_timer.h"
#include "screen_stopwatch.h"
#include "screen_settings.h"
#include "screen_sums.h"

// =====================================================
//  Screen table
//  Order MUST match the ScreenId enum in app.h.
// =====================================================

struct ScreenDef {
  void (*enter)();
  void (*leave)();
  bool (*update)();                  // returns true if the screen needs redrawing
  void (*draw)(bool full);
  bool (*handleEvent)(InputEvent e); // returns true if the event was used
  ScreenId parent;                   // where Back goes
  bool sumKeys;                      // SW1 to SW3 count sums on this screen
  bool autoReturn;                   // return to the clock after MENU_TIMEOUT_MS idle
};

static const ScreenDef SCREENS[SCREEN_COUNT] = {
  // SCREEN_CLOCK
  { screen_clock_enter, screen_clock_leave, screen_clock_update, screen_clock_draw,
    screen_clock_handleEvent, SCREEN_CLOCK, true, false },
  // SCREEN_MENU
  { screen_menu_enter, screen_menu_leave, screen_menu_update, screen_menu_draw,
    screen_menu_handleEvent, SCREEN_CLOCK, false, true },
  // SCREEN_TIMER
  { screen_timer_enter, screen_timer_leave, screen_timer_update, screen_timer_draw,
    screen_timer_handleEvent, SCREEN_MENU, true, false },
  // SCREEN_STOPWATCH
  { screen_stopwatch_enter, screen_stopwatch_leave, screen_stopwatch_update, screen_stopwatch_draw,
    screen_stopwatch_handleEvent, SCREEN_MENU, true, false },
  // SCREEN_SETTINGS
  { screen_settings_enter, screen_settings_leave, screen_settings_update, screen_settings_draw,
    screen_settings_handleEvent, SCREEN_MENU, false, true },
  // SCREEN_SUMS
  { screen_sums_enter, screen_sums_leave, screen_sums_update, screen_sums_draw,
    screen_sums_handleEvent, SCREEN_MENU, false, true },
};

// =====================================================
//  State
// =====================================================

static ScreenId s_current = SCREEN_CLOCK;
static bool     s_entered = false;      // false until the first screen is opened

// drawing
static bool s_needFull = true;          // next frame must repaint everything
static bool s_needDraw = false;         // next frame needs a (maybe partial) repaint
static bool s_hasRegion = false;
static int  s_rx0, s_ry0, s_rx1, s_ry1;   // flush region corners

// toast (pop-up)
static char          s_toastText[40];
static uint16_t      s_toastColor = 0;
static unsigned long s_toastEndMs = 0;
static bool          s_toastActive = false;

// backlight
static unsigned long s_lastWakeMs = 0;  // set by the app itself (e.g. timer finished)
static bool          s_dimmed = false;

// =====================================================
//  Navigation and drawing control
// =====================================================

ScreenId app_currentScreen() {
  return s_current;
}

void app_goto(ScreenId id) {
  if (id >= SCREEN_COUNT) return;
  if (s_entered && id == s_current) return;

  if (s_entered) SCREENS[s_current].leave();
  s_current = id;
  s_entered = true;

  input_clear();            // old events must not act on the new screen
  SCREENS[id].enter();
  s_needFull = true;
}

void app_back() {
  ScreenId p = SCREENS[s_current].parent;
  if (p != s_current) app_goto(p);
}

void app_requestRedraw() {
  s_needFull = true;
}

void app_flushRegion(int x, int y, int w, int h) {
  int x1 = x + w;
  int y1 = y + h;
  if (!s_hasRegion) {
    s_rx0 = x;  s_ry0 = y;  s_rx1 = x1;  s_ry1 = y1;
    s_hasRegion = true;
  } else {
    if (x  < s_rx0) s_rx0 = x;
    if (y  < s_ry0) s_ry0 = y;
    if (x1 > s_rx1) s_rx1 = x1;
    if (y1 > s_ry1) s_ry1 = y1;
  }
}

void app_toast(const char *text, uint16_t color, unsigned long ms) {
  strncpy(s_toastText, text, sizeof(s_toastText) - 1);
  s_toastText[sizeof(s_toastText) - 1] = '\0';
  s_toastColor = color;
  s_toastEndMs = millis() + ms;
  s_toastActive = true;
  s_needFull = true;
}

// =====================================================
//  Sum counter keys (SW1 to SW3 on clock, timer, stopwatch)
// =====================================================

static void countSum(int subject) {
  RtcTime now = { 2000, 1, 1, 0, 0, 0, 6 };   // fallback if the RTC fails
  rtc_getTime(now);                           // only overwrites 'now' on success

  int total = sum_add(subject, now);          // returns today's total for this subject

  char buf[40];
  snprintf(buf, sizeof(buf), "%s  +1   (%d)", sum_subjectName(subject), total);
  app_toast(buf, gfx_subjectColor(subject));
}

// =====================================================
//  Event dispatch
// =====================================================

static void dispatchEvent(InputEvent e) {
  const ScreenDef &def = SCREENS[s_current];

  // 1. sum counter keys (written once here, not in every screen)
  if (e >= EVT_BTN1 && e <= EVT_BTN3 && def.sumKeys) {
    countSum((int)e - (int)EVT_BTN1);
    return;
  }

  // 2. long press of SW4 = jump to the clock from anywhere
  if (e == EVT_BTN4_LONG) {
    app_goto(SCREEN_CLOCK);
    return;
  }

  // 3. everything else goes to the screen first
  bool used = def.handleEvent(e);
  if (used) s_needDraw = true;

  // 4. Back button: if the screen did not need it (e.g. it was not
  //    in the middle of editing something), go to the parent screen
  if (!used && e == EVT_BTN4) app_back();
}

// =====================================================
//  Backlight dimming and auto-return
// =====================================================

static unsigned long idleMs() {
  unsigned long a = input_msSinceActivity();
  unsigned long b = millis() - s_lastWakeMs;
  return (a < b) ? a : b;
}

static void updateBacklight() {
  bool wantDim = !timer_isAlarming() && idleMs() > IDLE_DIM_MS;
  if (wantDim != s_dimmed) {
    s_dimmed = wantDim;
    gfx_setBrightness(wantDim ? DIM_PERCENT : BRIGHT_PERCENT);
  }
}

static void checkAutoReturn() {
  if (SCREENS[s_current].autoReturn && !timer_isAlarming() && idleMs() > MENU_TIMEOUT_MS) {
    app_goto(SCREEN_CLOCK);
  }
}

// =====================================================
//  Drawing
// =====================================================

static void drawFrame() {
  // A repaint while a toast is showing must be a full one, because the
  // toast lives in the canvas and a partial repaint would smear it.
  bool full = s_needFull || (s_toastActive && s_needDraw);
  if (!full && !s_needDraw) return;

  s_hasRegion = false;
  SCREENS[s_current].draw(full);

  if (s_toastActive) gfx_drawToast(s_toastText, s_toastColor);

  if (full || !s_hasRegion) {
    gfx_flush();
  } else {
    gfx_flushRect(s_rx0, s_ry0, s_rx1 - s_rx0, s_ry1 - s_ry0);
  }

  s_needFull = false;
  s_needDraw = false;
}

// =====================================================
//  Setup and main update
// =====================================================

void app_init() {
  if (!gfx_init()) {
    Serial.println("app: display init failed (out of RAM)");
    while (true) delay(1000);
  }

  input_init();
  bool rtcOk = rtc_init();
  settings_init();     // must come before the screens (12h/24h is read by the clock)
  sum_init();
  timer_init();

  s_lastWakeMs = millis();
  app_goto(SCREEN_CLOCK);

  if (!rtcOk) {
    app_toast("RTC not responding", COL_BAD, 3000);
  } else if (rtc_wasReset()) {
    app_toast("Clock reset: set the time", COL_WARN, 3000);
  }
}

void app_update() {
  // 1. hardware and background logic
  input_update();
  sum_update();                       // does the delayed save to flash

  if (timer_update()) {               // true exactly once, when the countdown ends
    s_lastWakeMs = millis();          // wake the screen
    if (s_current != SCREEN_TIMER) app_goto(SCREEN_TIMER);
    else s_needDraw = true;
  }

  // 2. input events (the loop ends early if a screen change clears the queue)
  InputEvent e;
  while ((e = input_getEvent()) != EVT_NONE) {
    dispatchEvent(e);
  }

  // 3. housekeeping
  checkAutoReturn();

  // 4. let the active screen update itself
  if (SCREENS[s_current].update()) s_needDraw = true;

  // 5. toast expiry
  if (s_toastActive && (long)(millis() - s_toastEndMs) >= 0) {
    s_toastActive = false;
    s_needFull = true;                // repaint to wipe the toast off the canvas
  }

  updateBacklight();

  // 6. draw at most once per loop
  drawFrame();
}
