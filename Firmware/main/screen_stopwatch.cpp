#include "screen_stopwatch.h"
#include "app.h"
#include "config.h"
#include "gfx.h"
#include "stopwatch_logic.h"
#include <string.h>

// =====================================================
//  State
// =====================================================

static const int VISIBLE_LAPS = 3;

static int  s_lapScroll = 0;            // index of the first visible lap (0 = newest)

// snapshots of the stopwatch, to detect changes
static bool     s_run = false, s_act = false;
static int      s_lapCnt = 0;
static uint32_t s_shownCs = 0;          // hundredths shown on screen
static unsigned long s_lastTimeDraw = 0;

// which parts need repainting
static bool s_dState = true, s_dTime = true, s_dLaps = true;

// =====================================================
//  Layout (calculated in enter(), from the real font sizes)
// =====================================================

static int L_capS, L_capM, L_capLarge, L_capXL2, L_capXL1;
static int L_timeTop, L_labelTop, L_lapTop, L_rowH, L_lapAreaBottom;

static void computeLayout() {
  L_capS     = gfx_capHeight(FONT_SMALL);
  L_capM     = gfx_capHeight(FONT_MEDIUM);
  L_capLarge = gfx_capHeight(FONT_LARGE);
  L_capXL2   = gfx_capHeight(FONT_XLARGE, 2);
  L_capXL1   = gfx_capHeight(FONT_XLARGE, 1);

  L_timeTop   = GFX_TITLE_H + 14;
  L_labelTop  = L_timeTop + L_capXL2 + 14;
  L_lapTop    = L_labelTop + L_capS + 6;
  L_lapAreaBottom = TFT_HEIGHT - GFX_FOOTER_H - 2;

  L_rowH = (L_lapAreaBottom - L_lapTop) / VISIBLE_LAPS;
  if (L_rowH > 32) L_rowH = 32;
}

// =====================================================
//  Helpers
// =====================================================

// Repaints the background gradient over a rectangle so it matches the
// full-screen gradient exactly (same formula as gfx_gradientV).
static void restoreBg(int x, int y, int w, int h) {
  for (int i = 0; i < h; i++) {
    int yy = y + i;
    if (yy < 0 || yy >= TFT_HEIGHT) continue;
    uint8_t t = (uint8_t)((yy * 255) / (TFT_HEIGHT - 1));
    gfx_hLine(x, yy, w, gfx_blend(COL_BG, COL_BG2, t));
  }
}

static void repaint(int x, int y, int w, int h, void (*drawFn)()) {
  restoreBg(x, y, w, h);
  drawFn();
  app_flushRegion(x, y, w, h);
}

// Digits are drawn in fixed-width cells so the time does not wobble sideways.
static int cellWidth(char c, GfxFontId f, uint8_t sc) {
  char b[2] = { c, '\0' };
  if (c == ':') return gfx_textWidth(b, f, sc) + 8;
  if (c == '.') return gfx_textWidth(b, f, sc) + 4;
  return gfx_textWidth("0", f, sc) + 4;
}

static int cellsWidth(const char *s, GfxFontId f, uint8_t sc) {
  int w = 0;
  for (; *s; s++) w += cellWidth(*s, f, sc);
  return w;
}

static void drawCells(const char *s, int x, int top, GfxFontId f, uint8_t sc, uint16_t color) {
  for (; *s; s++) {
    int w = cellWidth(*s, f, sc);
    char b[2] = { *s, '\0' };
    gfx_text(b, x + w / 2, top, f, color, TEXT_CENTER, sc);
    x += w;
  }
}

static void formatMs(char *buf, size_t n, uint32_t ms) {      // MM:SS.cc
  unsigned long cs = (ms / 10UL) % 100UL;
  unsigned long s  = (ms / 1000UL) % 60UL;
  unsigned long m  = ms / 60000UL;
  snprintf(buf, n, "%02lu:%02lu.%02lu", m, s, cs);
}

static int maxLapScroll() {
  int m = sw_lapCount() - VISIBLE_LAPS;
  return (m < 0) ? 0 : m;
}

// =====================================================
//  Drawing the individual parts
// =====================================================

static void drawTitle() {
  const char *state = sw_isRunning() ? "Running" : (sw_isActive() ? "Stopped" : "Ready");
  gfx_drawTitleBar("Stopwatch", state);
}

static void drawHintLine() {
  if (sw_isRunning())      gfx_drawHint("Press: stop   Turn: lap   Hold: reset");
  else if (sw_isActive())  gfx_drawHint("Press: start   Turn: laps   Hold: reset");
  else                     gfx_drawHint("Press knob to start");
}

static void drawTime() {
  uint32_t ms = sw_elapsedMs();
  s_shownCs = ms / 10UL;
  s_lastTimeDraw = millis();

  uint32_t totalSec = ms / 1000UL;
  unsigned long h = totalSec / 3600UL;
  unsigned long m = (totalSec / 60UL) % 60UL;
  unsigned long s = totalSec % 60UL;
  if (h > 99) { h = 99; m = 59; s = 59; }

  uint16_t col = COL_TEXT_DIM;                         // zero and not started
  if (sw_isRunning())     col = COL_TEXT;
  else if (sw_isActive()) col = COL_WARN;              // stopped, holding a time

  char main[16];
  if (h == 0) {
    char cs[8];
    snprintf(main, sizeof(main), "%02lu:%02lu", m, s);
    snprintf(cs, sizeof(cs), ".%02lu", (unsigned long)((ms / 10UL) % 100UL));

    int mw = cellsWidth(main, FONT_XLARGE, 2);
    int cw = cellsWidth(cs, FONT_LARGE, 1);
    int x  = (TFT_WIDTH - (mw + 6 + cw)) / 2;
    if (x < 2) x = 2;

    drawCells(main, x, L_timeTop, FONT_XLARGE, 2, col);
    drawCells(cs, x + mw + 6, L_timeTop + L_capXL2 - L_capLarge, FONT_LARGE, 1,
              sw_isRunning() ? COL_ACCENT : col);          // same baseline as the big digits
  } else {
    snprintf(main, sizeof(main), "%lu:%02lu:%02lu", h, m, s);
    int mw = cellsWidth(main, FONT_XLARGE, 1);
    int x  = (TFT_WIDTH - mw) / 2;
    if (x < 2) x = 2;
    drawCells(main, x, L_timeTop + (L_capXL2 - L_capXL1) / 2, FONT_XLARGE, 1, col);
  }
}

static void drawLaps() {
  int n = sw_lapCount();

  // label line above the list
  char lbl[24];
  snprintf(lbl, sizeof(lbl), "Laps (%d)", n);
  gfx_text(lbl, GFX_MARGIN, L_labelTop, FONT_SMALL, COL_TEXT_DIM);

  if (n > VISIBLE_LAPS) {
    int last = s_lapScroll + VISIBLE_LAPS;
    if (last > n) last = n;
    snprintf(lbl, sizeof(lbl), "%d-%d of %d", s_lapScroll + 1, last, n);
    gfx_text(lbl, TFT_WIDTH - GFX_MARGIN, L_labelTop, FONT_SMALL, COL_TEXT_DIM, TEXT_RIGHT);
  }

  if (n == 0) {
    int midY = L_lapTop + (L_rowH * VISIBLE_LAPS - L_capS) / 2 - 4;
    gfx_text("No laps yet", TFT_WIDTH / 2, midY, FONT_SMALL, COL_TEXT_DIM, TEXT_CENTER);
    return;
  }

  int h = L_rowH - 4;
  int w = TFT_WIDTH - 2 * GFX_MARGIN;
  for (int r = 0; r < VISIBLE_LAPS; r++) {
    int idx = s_lapScroll + r;
    if (idx >= n) break;

    int y = L_lapTop + r * L_rowH;
    gfx_fillRoundRect(GFX_MARGIN, y, w, h, 6, COL_SURFACE);
    gfx_drawRoundRect(GFX_MARGIN, y, w, h, 6, COL_BORDER);

    char buf[20];
    snprintf(buf, sizeof(buf), "#%d", sw_lapNumber(idx));
    gfx_text(buf, GFX_MARGIN + 12, y + (h - L_capS) / 2, FONT_SMALL, COL_ACCENT);

    formatMs(buf, sizeof(buf), sw_lapSplit(idx));
    gfx_text(buf, GFX_MARGIN + 62, y + (h - L_capM) / 2, FONT_MEDIUM, COL_TEXT);

    formatMs(buf, sizeof(buf), sw_lapTotal(idx));
    gfx_text(buf, TFT_WIDTH - GFX_MARGIN - 12, y + (h - L_capS) / 2, FONT_SMALL,
             COL_TEXT_DIM, TEXT_RIGHT);
  }
}

// =====================================================
//  The screen contract
// =====================================================

void screen_stopwatch_enter() {
  computeLayout();
  s_lapScroll = 0;
  s_run = sw_isRunning();
  s_act = sw_isActive();
  s_lapCnt = sw_lapCount();
  s_shownCs = sw_elapsedMs() / 10UL;
  s_lastTimeDraw = millis();
  s_dState = s_dTime = s_dLaps = true;
}

void screen_stopwatch_leave() {
}

bool screen_stopwatch_update() {
  bool run = sw_isRunning();
  bool act = sw_isActive();
  int  lc  = sw_lapCount();

  if (run != s_run || act != s_act) s_dState = s_dTime = true;
  if (lc != s_lapCnt) {
    s_dLaps = true;
    if (s_lapScroll > maxLapScroll()) s_lapScroll = maxLapScroll();
  }

  // while running, redraw the time when the hundredths changed (at most every 40 ms)
  if (run) {
    uint32_t cs = sw_elapsedMs() / 10UL;
    if (cs != s_shownCs && (millis() - s_lastTimeDraw) >= 40) s_dTime = true;
  }

  s_run = run;  s_act = act;  s_lapCnt = lc;
  return s_dState || s_dTime || s_dLaps;
}

void screen_stopwatch_draw(bool full) {
  if (full) {
    gfx_drawBackground();
    drawTitle();
    drawTime();
    drawLaps();
    drawHintLine();
  } else {
    if (s_dState) {
      drawTitle();
      app_flushRegion(0, 0, TFT_WIDTH, GFX_TITLE_H);
      drawHintLine();
      app_flushRegion(0, TFT_HEIGHT - GFX_FOOTER_H, TFT_WIDTH, GFX_FOOTER_H);
    }
    if (s_dTime) {
      repaint(0, L_timeTop - 6, TFT_WIDTH, L_capXL2 + 12, drawTime);
    }
    if (s_dLaps) {
      repaint(0, L_labelTop - 4, TFT_WIDTH, L_lapAreaBottom - (L_labelTop - 4), drawLaps);
    }
  }
  s_dState = s_dTime = s_dLaps = false;
}

bool screen_stopwatch_handleEvent(InputEvent e) {
  switch (e) {
    case EVT_ENC_PRESS:
      sw_toggle();
      s_dState = s_dTime = true;
      return true;

    case EVT_ENC_RIGHT:
      if (sw_isRunning()) {
        if (sw_lap()) { s_lapScroll = 0; s_dLaps = true; }
        else app_toast("Lap list full", COL_WARN);
      } else if (s_lapScroll < maxLapScroll()) {
        s_lapScroll++;                       // towards older laps
        s_dLaps = true;
      }
      return true;

    case EVT_ENC_LEFT:
      if (!sw_isRunning() && s_lapScroll > 0) {
        s_lapScroll--;                       // towards newer laps
        s_dLaps = true;
      }
      return true;

    case EVT_ENC_LONG:
      sw_reset();
      s_lapScroll = 0;
      s_dState = s_dTime = s_dLaps = true;
      app_toast("Stopwatch reset", COL_WARN, 800);
      return true;

    default:
      return false;          // SW4 (Back) falls through to app.cpp: back to the menu
  }
}
