#include "screen_sums.h"
#include "app.h"
#include "config.h"
#include "gfx.h"
#include "rtc_driver.h"
#include "sum_store.h"
#include <string.h>

// =====================================================
//  screen_sums : history list + per-day editor
//
//  List mode
//    turn  : move the selection
//    press : edit the selected day
//    hold  : delete (press-hold again within 3 s to confirm)
//    SW4   : back to the menu
//
//  Edit mode
//    turn  : change the highlighted subject's count
//    press : next subject (after the last one: leave edit)
//    SW1-3 : jump straight to Maths / Physics / Chemistry
//    hold  : leave edit (SW4 also leaves edit)
// =====================================================

static const int ROW_H = 38;

static bool s_edit = false;
static int  s_sel = 0;               // newest-first index of the selected day
static int  s_first = 0;             // first visible row
static int  s_editSubject = 0;

static unsigned long s_deleteArmMs = 0;
static int           s_deleteIdx = -1;

static int L_capS, L_capM, L_capXL;
static int L_listTop, L_rows;

// =====================================================
//  Layout
// =====================================================

static void computeLayout() {
  L_capS  = gfx_capHeight(FONT_SMALL);
  L_capM  = gfx_capHeight(FONT_MEDIUM);
  L_capXL = gfx_capHeight(FONT_XLARGE);

  L_listTop = GFX_TITLE_H + 6;
  int bottom = TFT_HEIGHT - GFX_FOOTER_H - 2;
  L_rows = (bottom - L_listTop) / ROW_H;
  if (L_rows < 1) L_rows = 1;
}

// =====================================================
//  Helpers
// =====================================================

static void formatDay(const SumDay &d, char *buf, size_t n) {
  uint8_t wd = rtc_calcWeekday(d.year, d.month, d.day);
  snprintf(buf, n, "%s %02d %s %02d",
           rtc_weekdayName(wd), (int)d.day, rtc_monthName(d.month), (int)(d.year % 100));
}

// Draws "M12  P8  C5" right-aligned, each count in its subject colour.
static void drawCounts(int xRight, int y, const SumDay &d, GfxFontId font, bool dimZero) {
  for (int i = NUM_SUBJECTS - 1; i >= 0; i--) {
    char b[8];
    snprintf(b, sizeof(b), "%c%d", sum_subjectShort(i)[0], (int)d.count[i]);

    uint16_t c = gfx_subjectColor(i);
    if (dimZero && d.count[i] == 0) c = COL_TEXT_DIM;

    int w = gfx_textWidth(b, font);
    gfx_text(b, xRight, y, font, c, TEXT_RIGHT);
    xRight -= w + 10;
  }
}

static void keepSelectedVisible() {
  int n = sum_dayCount();
  int rows = L_rows;
  if (rows > n) rows = n;
  if (rows < 1) return;

  if (s_sel < s_first) s_first = s_sel;
  if (s_sel >= s_first + rows) s_first = s_sel - rows + 1;

  int maxFirst = n - rows;
  if (maxFirst < 0) maxFirst = 0;
  if (s_first > maxFirst) s_first = maxFirst;
  if (s_first < 0) s_first = 0;
}

// =====================================================
//  Drawing: history list
// =====================================================

static void drawRow(int r, int idx) {
  SumDay d;
  if (!sum_getDay(idx, d)) return;

  int x = GFX_MARGIN;
  int y = L_listTop + r * ROW_H;
  int w = TFT_WIDTH - 2 * GFX_MARGIN;
  int h = ROW_H - 4;
  bool sel = (idx == s_sel);

  gfx_fillRoundRect(x, y, w, h, 8, sel ? COL_SURFACE_HI : COL_SURFACE);
  gfx_drawRoundRect(x, y, w, h, 8, sel ? COL_ACCENT : COL_BORDER);

  char date[28];
  formatDay(d, date, sizeof(date));
  gfx_text(date, x + 12, y + (h - L_capS) / 2, FONT_SMALL,
           sel ? COL_TEXT : COL_TEXT_DIM);

  drawCounts(x + w - 12, y + (h - L_capM) / 2, d, FONT_MEDIUM, true);
}

static void drawList() {
  gfx_drawBackground();

  uint32_t all = 0;
  for (int i = 0; i < NUM_SUBJECTS; i++) all += sum_total(i);

  char right[20];
  snprintf(right, sizeof(right), "All %lu", (unsigned long)all);
  gfx_drawTitleBar("Sum Counter", right);

  int n = sum_dayCount();
  if (n == 0) {
    int mid = (L_listTop + TFT_HEIGHT - GFX_FOOTER_H) / 2;
    gfx_text("No history yet", TFT_WIDTH / 2, mid - 12, FONT_MEDIUM,
             COL_TEXT_DIM, TEXT_CENTER);
    gfx_text("Press SW1-SW3 on the clock", TFT_WIDTH / 2, mid + 12, FONT_SMALL,
             COL_TEXT_DIM, TEXT_CENTER);
    gfx_drawHint("Back: menu");
    return;
  }

  for (int r = 0; r < L_rows; r++) {
    int idx = s_first + r;
    if (idx >= n) break;
    drawRow(r, idx);
  }

  gfx_drawScrollbar(n, s_first, (L_rows > n) ? n : L_rows);

  bool armed = (s_deleteArmMs != 0) && (s_deleteIdx == s_sel) &&
               ((millis() - s_deleteArmMs) < 3000);
  gfx_drawHint(armed ? "Hold again to delete"
                     : "Turn: select   Press: edit   Hold: delete");
}

// =====================================================
//  Drawing: editor
// =====================================================

static void drawEdit() {
  SumDay d;
  if (!sum_getDay(s_sel, d)) {           // the day vanished: fall back to the list
    s_edit = false;
    drawList();
    return;
  }

  gfx_drawBackground();

  char date[28];
  formatDay(d, date, sizeof(date));
  gfx_drawTitleBar("Edit", date);

  int gap = 8;
  int w = (TFT_WIDTH - 2 * GFX_MARGIN - (NUM_SUBJECTS - 1) * gap) / NUM_SUBJECTS;
  int y = GFX_TITLE_H + 16;
  int h = 100;

  for (int i = 0; i < NUM_SUBJECTS; i++) {
    int x = GFX_MARGIN + i * (w + gap);
    bool sel = (i == s_editSubject);
    uint16_t col = gfx_subjectColor(i);

    gfx_drawCard(x, y, w, h, sel ? col : 0);
    if (sel) {
      gfx_drawRoundRect(x, y, w, h, 10, col);
      gfx_drawRoundRect(x + 1, y + 1, w - 2, h - 2, 9, col);
    }

    gfx_text(sum_subjectShort(i), x + w / 2, y + 12, FONT_SMALL,
             sel ? col : COL_TEXT_DIM, TEXT_CENTER);

    char b[8];
    snprintf(b, sizeof(b), "%d", (int)d.count[i]);
    int top = y + 12 + L_capS + ((h - 12 - L_capS) - L_capXL) / 2;
    gfx_text(b, x + w / 2, top, FONT_XLARGE, sel ? col : COL_TEXT, TEXT_CENTER);
  }

  int total = 0;
  for (int i = 0; i < NUM_SUBJECTS; i++) total += d.count[i];

  char tb[24];
  snprintf(tb, sizeof(tb), "Day total %d", total);
  gfx_text(tb, TFT_WIDTH / 2, y + h + 18, FONT_SMALL, COL_TEXT_DIM, TEXT_CENTER);

  gfx_drawHint("Turn: change   Press: next   Hold/Back: done");
}

// =====================================================
//  The screen contract
// =====================================================

void screen_sums_enter() {
  computeLayout();
  s_edit = false;
  s_deleteArmMs = 0;
  s_deleteIdx = -1;

  int n = sum_dayCount();
  if (s_sel >= n) s_sel = (n > 0) ? n - 1 : 0;
  if (s_sel < 0) s_sel = 0;

  keepSelectedVisible();
}

void screen_sums_leave() {
}

bool screen_sums_update() {
  // drop a pending delete confirmation once it has timed out
  if (s_deleteArmMs != 0 && (millis() - s_deleteArmMs) >= 3000) {
    s_deleteArmMs = 0;
    if (!s_edit) return true;      // hint line goes back to normal
  }
  return false;
}

void screen_sums_draw(bool full) {
  (void)full;                      // redraw everything; simple and fast enough
  if (s_edit) drawEdit();
  else        drawList();
}

bool screen_sums_handleEvent(InputEvent e) {
  int n = sum_dayCount();

  // ================= edit mode =================
  if (s_edit) {
    switch (e) {
      case EVT_ENC_LEFT:
      case EVT_ENC_RIGHT: {
        SumDay d;
        if (sum_getDay(s_sel, d)) {
          int step = input_encoderFast() ? 5 : 1;
          int delta = (e == EVT_ENC_RIGHT) ? step : -step;
          sum_setCount(s_sel, s_editSubject, (int)d.count[s_editSubject] + delta);
        }
        return true;
      }

      case EVT_ENC_PRESS:
        s_editSubject++;
        if (s_editSubject >= NUM_SUBJECTS) s_edit = false;   // walked past the last subject
        return true;

      case EVT_BTN1:
      case EVT_BTN2:
      case EVT_BTN3: {
        int s = (int)e - (int)EVT_BTN1;
        if (s >= 0 && s < NUM_SUBJECTS) s_editSubject = s;
        return true;
      }

      case EVT_ENC_LONG:
        s_edit = false;              // same as Back: leave without deleting anything
        return true;

      case EVT_BTN4:
        s_edit = false;
        return true;                 // consumed: stay on this screen

      default:
        return false;
    }
  }

  // ================= list mode =================
  switch (e) {
    case EVT_ENC_RIGHT:
      s_deleteArmMs = 0;
      if (n > 0) {
        s_sel = (s_sel + 1) % n;
        keepSelectedVisible();
      }
      return true;

    case EVT_ENC_LEFT:
      s_deleteArmMs = 0;
      if (n > 0) {
        s_sel = (s_sel + n - 1) % n;
        keepSelectedVisible();
      }
      return true;

    case EVT_ENC_PRESS:
      s_deleteArmMs = 0;
      if (n > 0) {
        s_edit = true;
        s_editSubject = 0;
      }
      return true;

    case EVT_ENC_LONG: {
      if (n == 0) return true;

      unsigned long now = millis();
      if (s_deleteArmMs != 0 && s_deleteIdx == s_sel && (now - s_deleteArmMs) < 3000) {
        char msg[40] = "Day deleted";
        SumDay d;
        if (sum_getDay(s_sel, d)) {
          char date[28];
          formatDay(d, date, sizeof(date));
          snprintf(msg, sizeof(msg), "Deleted %s", date);
        }

        sum_deleteDay(s_sel);

        int m = sum_dayCount();
        if (s_sel >= m && s_sel > 0) s_sel = m - 1;
        s_deleteArmMs = 0;
        keepSelectedVisible();

        app_toast(msg, COL_BAD, 1200);
      } else {
        s_deleteArmMs = now;
        s_deleteIdx = s_sel;
        app_toast("Hold again to delete", COL_WARN, 2000);
      }
      return true;
    }

    default:
      return false;                  // SW4: back to the menu
  }
}
