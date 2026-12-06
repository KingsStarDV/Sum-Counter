#include "screen_settings.h"
#include "app.h"
#include "config.h"
#include "gfx.h"
#include "rtc_driver.h"
#include "settings_store.h"
#include <string.h>

// =====================================================
//  screen_settings : the one place user preferences are changed
//  Only settings_store knows how they are saved.
// =====================================================

static unsigned long s_lastPoll = 0;

// snapshots, so update() only asks for a redraw when something changed
static bool s_last24  = false;
static bool s_lastFs  = false;
static bool s_lastRtc = false;

static int L_capS;

static void computeLayout() {
  L_capS = gfx_capHeight(FONT_SMALL);
}

static bool rtcOk() {
  RtcTime t;
  return rtc_getTime(t);
}

// =====================================================
//  The screen contract
// =====================================================

void screen_settings_enter() {
  computeLayout();
  s_last24   = settings_use24h();
  s_lastFs   = settings_fsOk();
  s_lastRtc  = rtcOk();
  s_lastPoll = millis();
}

void screen_settings_leave() {
}

bool screen_settings_update() {
  unsigned long now = millis();
  if (now - s_lastPoll < 1000) return false;    // the RTC check is slow: once a second is plenty
  s_lastPoll = now;

  bool changed = false;

  bool on = settings_use24h();
  if (on != s_last24) { s_last24 = on; changed = true; }

  bool fs = settings_fsOk();
  if (fs != s_lastFs) { s_lastFs = fs; changed = true; }

  bool rtc = rtcOk();
  if (rtc != s_lastRtc) { s_lastRtc = rtc; changed = true; }

  return changed;
}

void screen_settings_draw(bool full) {
  (void)full;                                   // the whole screen is cheap: always redraw it

  gfx_drawBackground();
  gfx_drawTitleBar("Settings", settings_use24h() ? "24H" : "12H");

  // ---- the one editable setting ----
  char val[8];
  strcpy(val, settings_use24h() ? "On" : "Off");
  gfx_drawMenuItem(0, "24-hour clock", val, true, ICON_SETTINGS);

  // ---- read-only status ----
  int x = GFX_MARGIN;
  int y = GFX_TITLE_H + 10 + GFX_ITEM_H + 10;
  int w = TFT_WIDTH - 2 * GFX_MARGIN;
  int h = 96;
  gfx_drawCard(x, y, w, h, 0);

  int labelX = x + 14;
  int valueX = x + w - 14;
  int ty = y + 12;

  gfx_text("System", labelX, ty, FONT_SMALL, COL_TEXT_DIM);
  ty += L_capS + 10;

  bool fs = settings_fsOk();
  gfx_text("Flash storage", labelX, ty, FONT_SMALL, COL_TEXT);
  gfx_text(fs ? "OK" : "Not available", valueX, ty, FONT_SMALL,
           fs ? COL_GOOD : COL_BAD, TEXT_RIGHT);
  ty += L_capS + 10;

  bool rtc = rtcOk();
  gfx_text("Clock (RTC)", labelX, ty, FONT_SMALL, COL_TEXT);
  gfx_text(rtc ? "OK" : "Not responding", valueX, ty, FONT_SMALL,
           rtc ? COL_GOOD : COL_BAD, TEXT_RIGHT);

  gfx_drawHint("Press: change   Back: menu");
}

bool screen_settings_handleEvent(InputEvent e) {
  if (e == EVT_ENC_LEFT || e == EVT_ENC_RIGHT || e == EVT_ENC_PRESS) {
    settings_setUse24h(!settings_use24h());
    s_last24 = settings_use24h();
    app_toast(s_last24 ? "24-hour clock" : "12-hour clock", COL_ACCENT, 800);
    app_requestRedraw();
    return true;
  }
  return false;                                 // SW4: back to the menu
}
