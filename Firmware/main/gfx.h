#pragma once
#include <Arduino.h>
#include "config.h"

// =====================================================
//  gfx.h : drawing toolkit + theme for the whole UI
//  Everything is drawn into a RAM canvas first.
//  Nothing appears on the display until you call
//  gfx_flush() or gfx_flushRect().
// =====================================================

// ---------- colour helper (RGB 0-255 -> 16-bit colour) ----------
constexpr uint16_t GFX_RGB(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

// ---------- theme palette (edit here to re-theme everything) ----------
constexpr uint16_t COL_BG         = GFX_RGB(10, 12, 18);    // main background (top)
constexpr uint16_t COL_BG2        = GFX_RGB(20, 26, 40);    // background (bottom of gradient)
constexpr uint16_t COL_SURFACE    = GFX_RGB(24, 30, 44);    // cards, rows
constexpr uint16_t COL_SURFACE_HI = GFX_RGB(38, 46, 68);    // raised surface, bar tracks
constexpr uint16_t COL_BORDER     = GFX_RGB(52, 62, 88);
constexpr uint16_t COL_TEXT       = GFX_RGB(240, 244, 250);
constexpr uint16_t COL_TEXT_DIM   = GFX_RGB(130, 140, 162);
constexpr uint16_t COL_ACCENT     = GFX_RGB(64, 156, 255);  // selection / highlights
constexpr uint16_t COL_GOOD       = GFX_RGB(60, 214, 140);
constexpr uint16_t COL_WARN       = GFX_RGB(255, 180, 60);
constexpr uint16_t COL_BAD        = GFX_RGB(255, 90, 90);

// subject colours (index 0,1,2 = MATH, PHY, CHEM)
constexpr uint16_t COL_MATH = GFX_RGB(90, 170, 255);
constexpr uint16_t COL_PHY  = GFX_RGB(255, 170, 60);
constexpr uint16_t COL_CHEM = GFX_RGB(80, 220, 150);
uint16_t gfx_subjectColor(int subject);

// ---------- shared layout sizes ----------
constexpr int GFX_MARGIN   = 10;
constexpr int GFX_TITLE_H  = 34;
constexpr int GFX_FOOTER_H = 22;
constexpr int GFX_ITEM_H   = 40;   // height of one menu row (including gap)

// ---------- enums ----------
enum GfxFontId {
  FONT_TINY,     // built-in 6x8 pixel font
  FONT_SMALL,    // FreeSans 9pt
  FONT_MEDIUM,   // FreeSans Bold 12pt
  FONT_LARGE,    // FreeSans Bold 18pt
  FONT_XLARGE    // FreeSans Bold 24pt (use scale 2 for a big clock)
};

enum GfxAlign { TEXT_LEFT, TEXT_CENTER, TEXT_RIGHT };

enum GfxIcon {
  ICON_NONE,
  ICON_CLOCK,
  ICON_TIMER,
  ICON_STOPWATCH,
  ICON_SETTINGS,
  ICON_SUMS,
  ICON_FLASH
};

// ---------- setup and display control ----------
bool gfx_init();                         // returns false if RAM for canvas ran out
void gfx_backlightOn();
void gfx_backlightOff();
void gfx_setBrightness(uint8_t percent); // 0 to 100 (inverted PNP handled inside)

// ---------- sending the canvas to the display ----------
void gfx_flush();                                  // whole screen
void gfx_flushRect(int x, int y, int w, int h);    // only one area (faster)

// ---------- background ----------
void gfx_clear(uint16_t color = COL_BG);
void gfx_drawBackground();                         // soft vertical gradient

// ---------- colour utilities ----------
uint16_t gfx_blend(uint16_t a, uint16_t b, uint8_t t);   // t: 0 = a, 255 = b

// ---------- basic shapes ----------
void gfx_fillRect(int x, int y, int w, int h, uint16_t color);
void gfx_drawRect(int x, int y, int w, int h, uint16_t color);
void gfx_fillRoundRect(int x, int y, int w, int h, int r, uint16_t color);
void gfx_drawRoundRect(int x, int y, int w, int h, int r, uint16_t color);
void gfx_drawLine(int x0, int y0, int x1, int y1, uint16_t color);
void gfx_hLine(int x, int y, int w, uint16_t color);
void gfx_vLine(int x, int y, int h, uint16_t color);
void gfx_fillCircle(int cx, int cy, int r, uint16_t color);
void gfx_drawCircle(int cx, int cy, int r, uint16_t color);
void gfx_gradientV(int x, int y, int w, int h, uint16_t top, uint16_t bottom);

// ---------- text ----------
// The y you give is the TOP of capital letters, so text lines up
// on the same baseline no matter what characters it contains.
// Returns the width of the drawn text in pixels.
int gfx_text(const char *s, int x, int y, GfxFontId font, uint16_t color,
             GfxAlign align = TEXT_LEFT, uint8_t scale = 1);
int gfx_textWidth(const char *s, GfxFontId font, uint8_t scale = 1);
int gfx_capHeight(GfxFontId font, uint8_t scale = 1);   // height of a capital letter

// ---------- UI widgets ----------
void gfx_drawCard(int x, int y, int w, int h, uint16_t accent = 0);
void gfx_drawTitleBar(const char *title, const char *rightText = nullptr);
void gfx_drawHint(const char *text);                    // footer line
int  gfx_menuRows();                                    // how many rows fit on screen
void gfx_drawMenuItem(int row, const char *label, const char *value,
                      bool selected, GfxIcon icon = ICON_NONE);
void gfx_drawScrollbar(int total, int firstVisible, int visible);
void gfx_drawProgressBar(int x, int y, int w, int h, float fraction, uint16_t color);
void gfx_drawRing(int cx, int cy, int radius, int thickness, float fraction,
                  uint16_t color, uint16_t trackColor = COL_SURFACE_HI);
void gfx_drawCounterChip(int x, int y, int w, int h, const char *label,
                         int value, uint16_t color);
void gfx_drawToast(const char *text, uint16_t color);   // small pill pop-up at bottom
void gfx_drawIcon(GfxIcon icon, int cx, int cy, int size, uint16_t color);
