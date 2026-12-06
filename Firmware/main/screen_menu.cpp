#include "screen_menu.h"
#include "app.h"
#include "config.h"
#include "gfx.h"
#include "rtc_driver.h"
#include "settings_store.h"
#include "stopwatch_logic.h"
#include "timer_logic.h"
#include "sum_store.h"
#include <string.h>

// =====================================================
//  The menu items. To add one: increase ITEM_COUNT and
//  add a line to ITEMS (plus a case in buildValue()).
// =====================================================

struct MenuItem {
  const char *label;
  GfxIcon     icon;
  ScreenId    target;
};

static const int ITEM_COUNT = 4;

static const MenuItem ITEMS[ITEM_COUNT] = {
  { "Timer",       ICON_TIMER,     SCREEN_TIMER     },
  { "Stopwatch",   ICON_STOPWATCH, SCREEN_STOPWATCH },
  { "Settings",    ICON_SETTINGS,  SCREEN_SETTINGS  },
  { "Sum Counter", ICON_SUMS,      SCREEN_SUMS      },
};

// =====================================================
//  State
// =====================================================

static const int VALUE_LEN = 16;

static int  s_selected = 0;        // stays the same when you come back from a sub-screen
static int  s_first = 0;           // first visible item (for scrolling)
static char s_values[ITEM_COUNT][VALUE_LEN];    // status text shown on the right of each row
static unsigned long s_lastPoll = 0;

// =====================================================
//  Status text for each row
// =====================================================

static void formatDuration(char *buf, size_t n, uint32_t secs) {
  uint32_t h = secs / 3600UL;
  uint32_t m = (secs / 60UL) % 60UL;
  uint32_t s = secs % 60UL;
  if (h > 0) snprintf(buf, n, "%lu:%02lu:%02lu", (unsigned long)h, (unsigned long)m, (unsigned long)s);
  else       snprintf(buf, n, "%02lu:%02lu", (unsigned long)m, (unsigned long)s);
}

// Fills 'out' with the status text for one item ("" = show nothing).
static void buildValue(int item, char *out) {
  out[0] = '\0';

  switch (item) {
    case 0: {   // Timer
      TimerState ts = timer_state();
      if (ts == TIMER_RUNNING) {
        formatDuration(out, VALUE_LEN, (timer_remainingMs() + 999UL) / 1000UL);
      } else if (ts == TIMER_PAUSED) {
        strcpy(out, "Paused");
      } else if (ts == TIMER_ALARMING) {
        strcpy(out, "Done");
      }
      break;
    }

    case 1: {   // Stopwatch
      if (sw_isActive()) {
        formatDuration(out, VALUE_LEN, sw_elapsedMs() / 1000UL);
      }
      break;
    }

    case 2: {   // Settings
      strcpy(out, settings_use24h() ? "24H" : "12H");
      break;
    }

    case 3: {   // Sum Counter: all subjects added up for today
      RtcTime now;
      if (rtc_getTime(now)) {
        int total = 0;
        for (int i = 0; i < NUM_SUBJECTS; i++) total += sum_countToday(i, now);
        snprintf(out, VALUE_LEN, "Today %d", total);
      }
      break;
    }
  }
}

// Rebuilds all status texts. Returns true if any of them changed.
static bool refreshValues() {
  bool changed = false;
  char tmp[VALUE_LEN];
  for (int i = 0; i < ITEM_COUNT; i++) {
    buildValue(i, tmp);
    if (strcmp(tmp, s_values[i]) != 0) {
      strcpy(s_values[i], tmp);
      changed = true;
    }
  }
  return changed;
}

// =====================================================
//  Scrolling
// =====================================================

static void keepSelectedVisible() {
  int rows = gfx_menuRows();
  if (rows > ITEM_COUNT) rows = ITEM_COUNT;

  if (s_selected < s_first) s_first = s_selected;
  if (s_selected >= s_first + rows) s_first = s_selected - rows + 1;

  int maxFirst = ITEM_COUNT - rows;
  if (s_first > maxFirst) s_first = maxFirst;
  if (s_first < 0) s_first = 0;
}

// =====================================================
//  The screen contract
// =====================================================

void screen_menu_enter() {
  if (s_selected < 0 || s_selected >= ITEM_COUNT) s_selected = 0;
  keepSelectedVisible();

  for (int i = 0; i < ITEM_COUNT; i++) s_values[i][0] = '\0';
  refreshValues();
  s_lastPoll = millis();
}

void screen_menu_leave() {
}

bool screen_menu_update() {
  // status texts only need checking a few times per second
  unsigned long now = millis();
  if (now - s_lastPoll < 250) return false;
  s_lastPoll = now;
  return refreshValues();
}

void screen_menu_draw(bool full) {
  (void)full;      // the whole menu is redrawn every time; it is simple and fast enough

  gfx_drawBackground();
  gfx_drawTitleBar("Menu");

  int rows = gfx_menuRows();
  if (rows > ITEM_COUNT) rows = ITEM_COUNT;

  for (int r = 0; r < rows; r++) {
    int item = s_first + r;
    const char *value = (s_values[item][0] != '\0') ? s_values[item] : nullptr;
    gfx_drawMenuItem(r, ITEMS[item].label, value, item == s_selected, ITEMS[item].icon);
  }

  gfx_drawScrollbar(ITEM_COUNT, s_first, rows);
  gfx_drawHint("Turn to scroll, press to select");
}

bool screen_menu_handleEvent(InputEvent e) {
  switch (e) {
    case EVT_ENC_RIGHT:
      s_selected = (s_selected + 1) % ITEM_COUNT;
      keepSelectedVisible();
      return true;

    case EVT_ENC_LEFT:
      s_selected = (s_selected + ITEM_COUNT - 1) % ITEM_COUNT;
      keepSelectedVisible();
      return true;

    case EVT_ENC_PRESS:
      app_goto(ITEMS[s_selected].target);
      return true;

    default:
      return false;      // SW4 (Back) is not used here, so app.cpp takes the menu back to the clock
  }
}
