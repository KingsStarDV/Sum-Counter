#include "screen_timer.h"
#include "app.h"
#include "config.h"
#include "gfx.h"
#include "timer_logic.h"
#include <string.h>

// =====================================================
//  Editing state
// =====================================================

// Order the knob press walks through. Field ids: 0 = hours, 1 = minutes, 2 = seconds, 3 = Start button
static const uint8_t ORDER[4] = { 1, 2, 0, 3 };
static int s_ord = 0;                       // position in ORDER

static int fieldId() {
  return ORDER[s_ord];
}

// =====================================================
//  Snapshots of the timer (to detect changes)
// =====================================================

static TimerState    s_state = TIMER_IDLE;
static uint32_t      s_secShown = 0xFFFFFFFFUL;
static int           s_degShown = -1;
static int           s_phase = 0;           // alarm flash phase (0 or 1)
static unsigned long s_lastTick = 0;

static bool s_dFull = true;                 // repaint everything
static bool s_dTick = false;                // repaint only the ring area

// =====================================================
//  Layout
// =====================================================

static const int RING_R = 80;
static const int RING_T = 10;

static int L_capS, L_capM, L_capXL, L_capLarge;
static int L_cx, L_cy;
static int L_ringX, L_ringY, L_ringS;       // repaint box around the ring
static int L_cardW, L_cardH, L_cardY, L_btnX, L_btnY, L_btnW, L_btnH;

static void computeLayout() {
  L_capS     = gfx_capHeight(FONT_SMALL);
  L_capM     = gfx_capHeight(FONT_MEDIUM);
  L_capXL    = gfx_capHeight(FONT_XLARGE);
  L_capLarge = gfx_capHeight(FONT_LARGE);

  L_cx = TFT_WIDTH / 2;
  L_cy = (GFX_TITLE_H + TFT_HEIGHT - GFX_FOOTER_H) / 2;
  L_ringX = L_cx - RING_R - 3;
  L_ringY = L_cy - RING_R - 3;
  L_ringS = 2 * RING_R + 6;

  L_cardW = (TFT_WIDTH - 2 * GFX_MARGIN - 2 * 8) / 3;
  L_cardH = 84;
  L_cardY = GFX_TITLE_H + 16;

  L_btnW = 200;
  L_btnH = 44;
  L_btnX = (TFT_WIDTH - L_btnW) / 2;
  L_btnY = L_cardY + L_cardH + 18;
}

// =====================================================
//  Helpers
// =====================================================

// Repaints the background gradient over a rectangle (same formula as gfx_gradientV).
static void restoreBg(int x, int y, int w, int h) {
  for (int i = 0; i < h; i++) {
    int yy = y + i;
    if (yy < 0 || yy >= TFT_HEIGHT) continue;
    uint8_t t = (uint8_t)((yy * 255) / (TFT_HEIGHT - 1));
    gfx_hLine(x, yy, w, gfx_blend(COL_BG, COL_BG2, t));
  }
}

static void formatDuration(char *buf, size_t n, uint32_t secs) {
  unsigned long h = secs / 3600UL;
  unsigned long m = (secs / 60UL) % 60UL;
  unsigned long s = secs % 60UL;
  if (h > 0) snprintf(buf, n, "%lu:%02lu:%02lu", h, m, s);
  else       snprintf(buf, n, "%02lu:%02lu", m, s);
}

// Changes the highlighted field by one knob click.
static void adjustField(int dir) {
  uint32_t d = timer_duration();
  int h = (int)(d / 3600UL);
  int m = (int)((d / 60UL) % 60UL);
  int s = (int)(d % 60UL);

  int step = input_encoderFast() ? 5 : 1;

  switch (fieldId()) {
    case 0: h = ((h + dir) % 100 + 100) % 100;            break;   // hours: always 1
    case 1: m = ((m + dir * step) % 60 + 60) % 60;        break;
    case 2: s = ((s + dir * step) % 60 + 60) % 60;        break;
  }
  timer_setDuration((uint32_t)h * 3600UL + (uint32_t)m * 60UL + (uint32_t)s);
}

// =====================================================
//  Drawing: title and hint
// =====================================================

static void drawTitle() {
  const char *right = "Set";
  switch (s_state) {
    case TIMER_IDLE:     right = "Set";     break;
    case TIMER_RUNNING:  right = "Running"; break;
    case TIMER_PAUSED:   right = "Paused";  break;
    case TIMER_ALARMING: right = "Done";    break;
  }
  gfx_drawTitleBar("Timer", right);
}

static void drawHintLine() {
  switch (s_state) {
    case TIMER_IDLE:
      if (fieldId() == 3) gfx_drawHint("Press: start   Turn: edit");
      else                gfx_drawHint("Turn: change   Press: next");
      break;
    case TIMER_RUNNING:  gfx_drawHint("Press: pause   Hold: cancel");  break;
    case TIMER_PAUSED:   gfx_drawHint("Press: resume   Hold: cancel"); break;
    case TIMER_ALARMING: gfx_drawHint("Press to dismiss");             break;
  }
}

// =====================================================
//  Drawing: setting screen
// =====================================================

static void drawIdle() {
  uint32_t d = timer_duration();
  int vals[3] = { (int)(d / 3600UL), (int)((d / 60UL) % 60UL), (int)(d % 60UL) };
  const char *labels[3] = { "HOURS", "MIN", "SEC" };

  for (int i = 0; i < 3; i++) {
    int x = GFX_MARGIN + i * (L_cardW + 8);
    bool sel = (fieldId() == i);

    gfx_drawCard(x, L_cardY, L_cardW, L_cardH, sel ? COL_ACCENT : 0);
    if (sel) {
      gfx_drawRoundRect(x, L_cardY, L_cardW, L_cardH, 10, COL_ACCENT);
      gfx_drawRoundRect(x + 1, L_cardY + 1, L_cardW - 2, L_cardH - 2, 9, COL_ACCENT);
    }

    gfx_text(labels[i], x + L_cardW / 2, L_cardY + 12, FONT_SMALL,
             sel ? COL_ACCENT : COL_TEXT_DIM, TEXT_CENTER);

    char b[8];
    snprintf(b, sizeof(b), "%02d", vals[i]);
    int top = L_cardY + 12 + L_capS + ((L_cardH - 12 - L_capS) - L_capXL) / 2;
    gfx_text(b, x + L_cardW / 2, top, FONT_XLARGE, sel ? COL_ACCENT : COL_TEXT, TEXT_CENTER);
  }

  // Start button
  bool sel = (fieldId() == 3);
  bool canStart = (d > 0);
  if (sel) {
    gfx_fillRoundRect(L_btnX, L_btnY, L_btnW, L_btnH, 12, canStart ? COL_ACCENT : COL_SURFACE_HI);
  } else {
    gfx_fillRoundRect(L_btnX, L_btnY, L_btnW, L_btnH, 12, COL_SURFACE);
    gfx_drawRoundRect(L_btnX, L_btnY, L_btnW, L_btnH, 12, COL_BORDER);
  }
  uint16_t tc = sel ? (canStart ? COL_BG : COL_TEXT_DIM) : (canStart ? COL_TEXT : COL_TEXT_DIM);
  gfx_text("START", L_cx, L_btnY + (L_btnH - L_capM) / 2, FONT_MEDIUM, tc, TEXT_CENTER);
}

// =====================================================
//  Drawing: ring (running, paused, alarm)
// =====================================================

static void drawRingPart() {
  bool alarm = (s_state == TIMER_ALARMING);

  uint32_t sec = (timer_remainingMs() + 999UL) / 1000UL;
  float    f   = timer_fractionLeft();
  if (alarm) { sec = 0; f = 1.0f; }

  // remember what is on screen, so update() knows when it changed
  s_secShown = sec;
  s_degShown = (int)(f * 720.0f);
  s_lastTick = millis();

  uint16_t col = COL_ACCENT;
  if (s_state == TIMER_PAUSED)           col = COL_WARN;
  else if (alarm)                        col = s_phase ? COL_BAD : COL_WARN;
  else if (sec <= 10)                    col = COL_WARN;

  gfx_drawRing(L_cx, L_cy, RING_R, RING_T, f, col);

  // countdown in the middle
  char buf[16];
  formatDuration(buf, sizeof(buf), sec);
  GfxFontId font = (sec >= 3600UL) ? FONT_LARGE : FONT_XLARGE;
  int cap = (sec >= 3600UL) ? L_capLarge : L_capXL;
  int top = L_cy - cap / 2 - 8;
  gfx_text(buf, L_cx, top, font, alarm ? COL_BAD : COL_TEXT, TEXT_CENTER);

  // small line under it
  int lineTop = top + cap + 14;
  if (alarm) {
    gfx_text("Time's up!", L_cx, lineTop, FONT_SMALL, COL_BAD, TEXT_CENTER);
  } else {
    char of[24], dur[16];
    formatDuration(dur, sizeof(dur), timer_duration());
    snprintf(of, sizeof(of), "of %s", dur);
    gfx_text(of, L_cx, lineTop, FONT_SMALL, COL_TEXT_DIM, TEXT_CENTER);
  }
}

// =====================================================
//  Drawing: whole screen
// =====================================================

static void drawAll() {
  if (s_state == TIMER_ALARMING && s_phase == 1) gfx_clear(GFX_RGB(90, 20, 20));   // flash
  else                                           gfx_drawBackground();

  drawTitle();
  if (s_state == TIMER_IDLE) drawIdle();
  else                       drawRingPart();
  drawHintLine();
}

// =====================================================
//  The screen contract
// =====================================================

void screen_timer_enter() {
  computeLayout();
  s_ord = 0;                                  // start on minutes
  s_state = timer_state();
  s_phase = (timer_alarmElapsedMs() / 500UL) & 1;
  s_secShown = 0xFFFFFFFFUL;
  s_degShown = -1;
  s_lastTick = millis();
  s_dFull = true;
  s_dTick = false;
}

void screen_timer_leave() {
}

bool screen_timer_update() {
  TimerState st = timer_state();
  if (st != s_state) {
    s_state = st;
    s_dFull = true;
    if (st == TIMER_ALARMING) s_phase = 0;
  }

  if (st == TIMER_RUNNING || st == TIMER_PAUSED) {
    uint32_t sec = (timer_remainingMs() + 999UL) / 1000UL;
    int deg = (int)(timer_fractionLeft() * 720.0f);
    if ((sec != s_secShown || deg != s_degShown) && (millis() - s_lastTick) >= 100) {
      s_dTick = true;
    }
  }

  if (st == TIMER_ALARMING) {
    int phase = (timer_alarmElapsedMs() / 500UL) & 1;
    if (phase != s_phase) {
      s_phase = phase;
      s_dFull = true;
    }
  }

  return s_dFull || s_dTick;
}

void screen_timer_draw(bool full) {
  if (full || s_dFull) {
    drawAll();                                // no region given: app sends the whole screen
  } else if (s_dTick) {
    restoreBg(L_ringX, L_ringY, L_ringS, L_ringS);
    drawRingPart();
    app_flushRegion(L_ringX, L_ringY, L_ringS, L_ringS);
  }
  s_dFull = false;
  s_dTick = false;
}

bool screen_timer_handleEvent(InputEvent e) {
  // ---------- alarm: press or Back dismisses ----------
  if (s_state == TIMER_ALARMING) {
    if (e == EVT_ENC_PRESS || e == EVT_ENC_LONG || e == EVT_BTN4) {
      timer_dismiss();
      s_state = timer_state();
      s_dFull = true;
    }
    return true;                              // everything is "used" while the alarm rings
  }

  // ---------- running or paused ----------
  if (s_state == TIMER_RUNNING || s_state == TIMER_PAUSED) {
    if (e == EVT_ENC_PRESS) {
      timer_toggle();
      s_state = timer_state();
      s_dFull = true;
      return true;
    }
    if (e == EVT_ENC_LONG) {
      timer_reset();
      s_state = timer_state();
      s_dFull = true;
      app_toast("Timer cancelled", COL_WARN, 800);
      return true;
    }
    return false;                             // SW4: back to the menu, the timer keeps running
  }

  // ---------- setting the duration ----------
  switch (e) {
    case EVT_ENC_RIGHT:
    case EVT_ENC_LEFT:
      if (fieldId() == 3) s_ord = 0;          // turning on Start goes back to editing
      else adjustField(e == EVT_ENC_RIGHT ? 1 : -1);
      s_dFull = true;
      return true;

    case EVT_ENC_PRESS:
      if (fieldId() == 3) {
        if (timer_start()) {
          s_state = timer_state();
        } else {
          app_toast("Set a time first", COL_WARN, 1000);
        }
      } else {
        s_ord++;                              // Min -> Sec -> Hours -> Start
      }
      s_dFull = true;
      return true;

    default:
      return false;                           // SW4: back to the menu
  }
}
