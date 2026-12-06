#include "gfx.h"
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <math.h>

// If the picture is garbage or blank, try SPI_MODE3 here
// (some modules without a CS pin need it).
static const uint8_t TFT_SPI_MODE = SPI_MODE0;

static Adafruit_ST7789 tft(&SPI, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);
static GFXcanvas16 *canvas = nullptr;

static uint8_t s_brightness = 100;   // remembered brightness, 0 to 100
static bool    s_backlightOn = false;

// =====================================================
//  Setup and backlight
// =====================================================

static void writeBacklight(uint8_t percent) {
  // BL_ON == 0 means the PNP transistor inverts the signal:
  // a LOW pin = fully bright, so duty is flipped.
  uint8_t level = (uint8_t)((percent * 255UL) / 100UL);
  uint8_t duty  = (BL_ON == 0) ? (uint8_t)(255 - level) : level;
  analogWrite(PIN_TFT_BL, duty);
}

void gfx_setBrightness(uint8_t percent) {
  if (percent > 100) percent = 100;
  s_brightness = percent;
  if (s_backlightOn) writeBacklight(s_brightness);
}

void gfx_backlightOn() {
  s_backlightOn = true;
  writeBacklight(s_brightness);
}

void gfx_backlightOff() {
  s_backlightOn = false;
  writeBacklight(0);
}

bool gfx_init() {
  // Keep the backlight off while starting, so you don't see a white flash.
  pinMode(PIN_TFT_BL, OUTPUT);
  gfx_backlightOff();

  // Choose the SPI0 pins BEFORE the library starts SPI.
  SPI.setSCK(PIN_TFT_SCK);
  SPI.setTX(PIN_TFT_MOSI);
  // The core would otherwise claim GPIO16 as SPI "MISO", which is your DC pin.
  // The display never sends data back, so park the unused RX on GPIO0 instead.
  // (GPIO0 must stay unused on your board.)
  SPI.setRX(0);

  tft.init(TFT_NATIVE_WIDTH, TFT_NATIVE_HEIGHT, TFT_SPI_MODE);
  tft.setSPISpeed(TFT_SPI_HZ);   // if this line gives a compile error, delete it
  tft.setRotation(TFT_ROTATION);
  tft.fillScreen(COL_BG);

  canvas = new GFXcanvas16(TFT_WIDTH, TFT_HEIGHT);
  if (canvas == nullptr || canvas->getBuffer() == nullptr) {
    Serial.println("gfx: not enough RAM for the canvas");
    return false;
  }
  canvas->setTextWrap(false);
  gfx_drawBackground();
  gfx_flush();

  gfx_backlightOn();
  return true;
}

// =====================================================
//  Sending the canvas to the display
// =====================================================

void gfx_flush() {
  gfx_flushRect(0, 0, TFT_WIDTH, TFT_HEIGHT);
}

void gfx_flushRect(int x, int y, int w, int h) {
  if (canvas == nullptr) return;

  // clip to the screen
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > TFT_WIDTH)  w = TFT_WIDTH - x;
  if (y + h > TFT_HEIGHT) h = TFT_HEIGHT - y;
  if (w <= 0 || h <= 0) return;

  uint16_t *buf = canvas->getBuffer();
  tft.startWrite();
  tft.setAddrWindow(x, y, w, h);
  for (int row = 0; row < h; row++) {
    tft.writePixels(buf + (y + row) * TFT_WIDTH + x, w);
  }
  tft.endWrite();
}

// =====================================================
//  Background and colour utilities
// =====================================================

void gfx_clear(uint16_t color) {
  canvas->fillScreen(color);
}

void gfx_drawBackground() {
  gfx_gradientV(0, 0, TFT_WIDTH, TFT_HEIGHT, COL_BG, COL_BG2);
}

uint16_t gfx_blend(uint16_t a, uint16_t b, uint8_t t) {
  int ar = (a >> 11) & 0x1F, ag = (a >> 5) & 0x3F, ab = a & 0x1F;
  int br = (b >> 11) & 0x1F, bg = (b >> 5) & 0x3F, bb = b & 0x1F;
  int r  = ar + ((br - ar) * t) / 255;
  int g  = ag + ((bg - ag) * t) / 255;
  int bl = ab + ((bb - ab) * t) / 255;
  return (uint16_t)((r << 11) | (g << 5) | bl);
}

uint16_t gfx_subjectColor(int subject) {
  switch (subject) {
    case 0:  return COL_MATH;
    case 1:  return COL_PHY;
    case 2:  return COL_CHEM;
    default: return COL_ACCENT;
  }
}

// =====================================================
//  Basic shapes (thin wrappers around the canvas)
// =====================================================

void gfx_fillRect(int x, int y, int w, int h, uint16_t c)               { canvas->fillRect(x, y, w, h, c); }
void gfx_drawRect(int x, int y, int w, int h, uint16_t c)               { canvas->drawRect(x, y, w, h, c); }
void gfx_fillRoundRect(int x, int y, int w, int h, int r, uint16_t c)   { canvas->fillRoundRect(x, y, w, h, r, c); }
void gfx_drawRoundRect(int x, int y, int w, int h, int r, uint16_t c)   { canvas->drawRoundRect(x, y, w, h, r, c); }
void gfx_drawLine(int x0, int y0, int x1, int y1, uint16_t c)           { canvas->drawLine(x0, y0, x1, y1, c); }
void gfx_hLine(int x, int y, int w, uint16_t c)                         { canvas->drawFastHLine(x, y, w, c); }
void gfx_vLine(int x, int y, int h, uint16_t c)                         { canvas->drawFastVLine(x, y, h, c); }
void gfx_fillCircle(int cx, int cy, int r, uint16_t c)                  { canvas->fillCircle(cx, cy, r, c); }
void gfx_drawCircle(int cx, int cy, int r, uint16_t c)                  { canvas->drawCircle(cx, cy, r, c); }

void gfx_gradientV(int x, int y, int w, int h, uint16_t top, uint16_t bottom) {
  if (h <= 0) return;
  for (int i = 0; i < h; i++) {
    uint8_t t = (h == 1) ? 0 : (uint8_t)((i * 255) / (h - 1));
    canvas->drawFastHLine(x, y + i, w, gfx_blend(top, bottom, t));
  }
}

// =====================================================
//  Text
// =====================================================

static void applyFont(GfxFontId f, uint8_t scale) {
  switch (f) {
    case FONT_TINY:   canvas->setFont(nullptr);               break;
    case FONT_SMALL:  canvas->setFont(&FreeSans9pt7b);        break;
    case FONT_MEDIUM: canvas->setFont(&FreeSansBold12pt7b);   break;
    case FONT_LARGE:  canvas->setFont(&FreeSansBold18pt7b);   break;
    case FONT_XLARGE: canvas->setFont(&FreeSansBold24pt7b);   break;
  }
  canvas->setTextSize(scale < 1 ? 1 : scale);
}

int gfx_textWidth(const char *s, GfxFontId font, uint8_t scale) {
  int16_t x1, y1; uint16_t w, h;
  applyFont(font, scale);
  canvas->getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  return w;
}

int gfx_capHeight(GfxFontId font, uint8_t scale) {
  int16_t x1, y1; uint16_t w, h;
  applyFont(font, scale);
  canvas->getTextBounds("H", 0, 0, &x1, &y1, &w, &h);
  return h;
}

int gfx_text(const char *s, int x, int y, GfxFontId font, uint16_t color,
             GfxAlign align, uint8_t scale) {
  int16_t x1, y1, rx1, ry1;
  uint16_t w, h, rw, rh;
  applyFont(font, scale);
  canvas->getTextBounds(s, 0, 0, &x1, &y1, &w, &h);       // this string
  canvas->getTextBounds("H", 0, 0, &rx1, &ry1, &rw, &rh); // reference capital

  int left = x;
  if (align == TEXT_CENTER)     left = x - (int)w / 2;
  else if (align == TEXT_RIGHT) left = x - (int)w;

  canvas->setTextColor(color);
  canvas->setCursor(left - x1, y - ry1);   // y is the top of capital letters
  canvas->print(s);
  return w;
}

// =====================================================
//  Widgets
// =====================================================

void gfx_drawCard(int x, int y, int w, int h, uint16_t accent) {
  canvas->fillRoundRect(x, y, w, h, 10, COL_SURFACE);
  canvas->drawRoundRect(x, y, w, h, 10, COL_BORDER);
  if (accent != 0) {
    canvas->fillRoundRect(x + 12, y, w - 24, 3, 1, accent);
  }
}

void gfx_drawTitleBar(const char *title, const char *rightText) {
  gfx_gradientV(0, 0, TFT_WIDTH, GFX_TITLE_H - 2, COL_SURFACE_HI, COL_SURFACE);
  canvas->fillRect(0, GFX_TITLE_H - 2, TFT_WIDTH, 2, COL_ACCENT);

  int capM = gfx_capHeight(FONT_MEDIUM);
  gfx_text(title, GFX_MARGIN, (GFX_TITLE_H - 2 - capM) / 2, FONT_MEDIUM, COL_TEXT);

  if (rightText != nullptr) {
    int capS = gfx_capHeight(FONT_SMALL);
    gfx_text(rightText, TFT_WIDTH - GFX_MARGIN, (GFX_TITLE_H - 2 - capS) / 2,
             FONT_SMALL, COL_TEXT_DIM, TEXT_RIGHT);
  }
}

void gfx_drawHint(const char *text) {
  int y = TFT_HEIGHT - GFX_FOOTER_H;
  canvas->fillRect(0, y, TFT_WIDTH, GFX_FOOTER_H, COL_BG2);
  canvas->drawFastHLine(0, y, TFT_WIDTH, COL_BORDER);
  int cap = gfx_capHeight(FONT_SMALL);
  gfx_text(text, TFT_WIDTH / 2, y + (GFX_FOOTER_H - cap) / 2, FONT_SMALL,
           COL_TEXT_DIM, TEXT_CENTER);
}

int gfx_menuRows() {
  return (TFT_HEIGHT - GFX_TITLE_H - GFX_FOOTER_H - 6) / GFX_ITEM_H;
}

void gfx_drawMenuItem(int row, const char *label, const char *value,
                      bool selected, GfxIcon icon) {
  int x = GFX_MARGIN;
  int y = GFX_TITLE_H + 6 + row * GFX_ITEM_H;
  int w = TFT_WIDTH - 2 * GFX_MARGIN;
  int h = GFX_ITEM_H - 6;

  uint16_t bg   = selected ? COL_ACCENT : COL_SURFACE;
  uint16_t fg   = selected ? COL_BG     : COL_TEXT;
  uint16_t fgDim = selected ? COL_BG    : COL_TEXT_DIM;

  canvas->fillRoundRect(x, y, w, h, 8, bg);
  if (!selected) canvas->drawRoundRect(x, y, w, h, 8, COL_BORDER);

  int textX = x + 14;
  if (icon != ICON_NONE) {
    gfx_drawIcon(icon, x + 24, y + h / 2, 22, fg);
    textX = x + 50;
  }

  int cap = gfx_capHeight(FONT_MEDIUM);
  gfx_text(label, textX, y + (h - cap) / 2, FONT_MEDIUM, fg);

  if (value != nullptr) {
    int capS = gfx_capHeight(FONT_SMALL);
    gfx_text(value, x + w - 14, y + (h - capS) / 2, FONT_SMALL, fgDim, TEXT_RIGHT);
  }
}

void gfx_drawScrollbar(int total, int firstVisible, int visible) {
  if (total <= visible) return;
  int x = TFT_WIDTH - 6;
  int y = GFX_TITLE_H + 6;
  int h = visible * GFX_ITEM_H - 6;
  canvas->fillRoundRect(x, y, 3, h, 1, COL_SURFACE_HI);

  int thumbH = (h * visible) / total;
  if (thumbH < 12) thumbH = 12;
  int thumbY = y + ((h - thumbH) * firstVisible) / (total - visible);
  canvas->fillRoundRect(x, thumbY, 3, thumbH, 1, COL_ACCENT);
}

void gfx_drawProgressBar(int x, int y, int w, int h, float fraction, uint16_t color) {
  if (fraction < 0) fraction = 0;
  if (fraction > 1) fraction = 1;
  int r = h / 2;
  canvas->fillRoundRect(x, y, w, h, r, COL_SURFACE_HI);
  int fw = (int)(w * fraction);
  if (fw > 0) {
    if (fw < h) fw = h;   // smallest filled shape is a round dot
    canvas->fillRoundRect(x, y, fw, h, r, color);
  }
}

// --- ring (circular progress) ---
// angles are in degrees, 0 = top, going clockwise
static void arcSegment(int cx, int cy, float rOut, float rIn,
                       float deg0, float deg1, uint16_t color) {
  float span = deg1 - deg0;
  if (span <= 0) return;
  int steps = (int)(span / 6.0f) + 1;

  float a = deg0 * DEG_TO_RAD;
  int pox = cx + (int)lroundf(rOut * sinf(a)), poy = cy - (int)lroundf(rOut * cosf(a));
  int pix = cx + (int)lroundf(rIn  * sinf(a)), piy = cy - (int)lroundf(rIn  * cosf(a));

  for (int i = 1; i <= steps; i++) {
    a = (deg0 + span * i / steps) * DEG_TO_RAD;
    int nox = cx + (int)lroundf(rOut * sinf(a)), noy = cy - (int)lroundf(rOut * cosf(a));
    int nix = cx + (int)lroundf(rIn  * sinf(a)), niy = cy - (int)lroundf(rIn  * cosf(a));
    canvas->fillTriangle(pox, poy, pix, piy, nox, noy, color);
    canvas->fillTriangle(pix, piy, nix, niy, nox, noy, color);
    pox = nox; poy = noy; pix = nix; piy = niy;
  }
}

void gfx_drawRing(int cx, int cy, int radius, int thickness, float fraction,
                  uint16_t color, uint16_t trackColor) {
  if (fraction < 0) fraction = 0;
  if (fraction > 1) fraction = 1;
  float rOut = radius;
  float rIn  = radius - thickness;

  arcSegment(cx, cy, rOut, rIn, 0, 360, trackColor);

  if (fraction > 0) {
    float endDeg = 360.0f * fraction;
    arcSegment(cx, cy, rOut, rIn, 0, endDeg, color);

    // rounded ends
    float rMid = (rOut + rIn) / 2.0f;
    int capR = thickness / 2;
    canvas->fillCircle(cx, cy - (int)lroundf(rMid), capR, color);   // start (top)
    float a = endDeg * DEG_TO_RAD;
    canvas->fillCircle(cx + (int)lroundf(rMid * sinf(a)),
                       cy - (int)lroundf(rMid * cosf(a)), capR, color);
  }
}

void gfx_drawCounterChip(int x, int y, int w, int h, const char *label,
                         int value, uint16_t color) {
  canvas->fillRoundRect(x, y, w, h, 8, COL_SURFACE);
  canvas->drawRoundRect(x, y, w, h, 8, COL_BORDER);
  canvas->fillRoundRect(x + 10, y + h - 4, w - 20, 3, 1, color);   // coloured underline

  int capS = gfx_capHeight(FONT_SMALL);
  int capM = gfx_capHeight(FONT_MEDIUM);
  gfx_text(label, x + w / 2, y + 6, FONT_SMALL, COL_TEXT_DIM, TEXT_CENTER);

  char buf[12];
  snprintf(buf, sizeof(buf), "%d", value);
  gfx_text(buf, x + w / 2, y + 6 + capS + 6, FONT_MEDIUM, color, TEXT_CENTER);
  (void)capM;
}

void gfx_drawToast(const char *text, uint16_t color) {
  int cap = gfx_capHeight(FONT_SMALL);
  int w = gfx_textWidth(text, FONT_SMALL) + 32;
  int h = 30;
  int x = (TFT_WIDTH - w) / 2;
  int y = TFT_HEIGHT - h - 10;
  canvas->fillRoundRect(x, y, w, h, h / 2, color);
  gfx_text(text, TFT_WIDTH / 2, y + (h - cap) / 2, FONT_SMALL, COL_BG, TEXT_CENTER);
}

// =====================================================
//  Icons (simple vector shapes, easy to refine later)
// =====================================================

void gfx_drawIcon(GfxIcon icon, int cx, int cy, int s, uint16_t c) {
  int h = s / 2;
  switch (icon) {
    case ICON_CLOCK:
      canvas->drawCircle(cx, cy, h, c);
      canvas->drawCircle(cx, cy, h - 1, c);
      canvas->drawFastVLine(cx, cy - h + 4, h - 3, c);
      canvas->drawFastHLine(cx, cy, h - 4, c);
      break;

    case ICON_TIMER:   // hourglass
      canvas->fillRect(cx - h + 2, cy - h, s - 4, 2, c);
      canvas->fillRect(cx - h + 2, cy + h - 2, s - 4, 2, c);
      canvas->drawTriangle(cx - h + 3, cy - h + 2, cx + h - 3, cy - h + 2, cx, cy, c);
      canvas->drawTriangle(cx - h + 3, cy + h - 2, cx + h - 3, cy + h - 2, cx, cy, c);
      break;

    case ICON_STOPWATCH:
      canvas->drawCircle(cx, cy + 2, h - 2, c);
      canvas->drawCircle(cx, cy + 2, h - 3, c);
      canvas->fillRect(cx - 2, cy - h, 5, 3, c);
      canvas->drawLine(cx, cy + 2, cx + h / 2, cy + 2 - h / 2, c);
      break;

    case ICON_SETTINGS:   // gear
      for (int k = 0; k < 8; k++) {
        float a = k * 45.0f * DEG_TO_RAD;
        canvas->fillCircle(cx + (int)lroundf((h - 2) * cosf(a)),
                           cy + (int)lroundf((h - 2) * sinf(a)), 2, c);
      }
      canvas->drawCircle(cx, cy, h - 4, c);
      canvas->drawCircle(cx, cy, h - 5, c);
      canvas->fillCircle(cx, cy, h / 3, c);
      break;

    case ICON_SUMS:   // plus inside a rounded square
      canvas->drawRoundRect(cx - h, cy - h, s, s, 4, c);
      canvas->fillRect(cx - h / 2, cy - 1, h, 3, c);
      canvas->fillRect(cx - 1, cy - h / 2, 3, h, c);
      break;

    case ICON_FLASH:   // lightning bolt
      canvas->fillTriangle(cx + 3, cy - h, cx - h / 2, cy + 2, cx + 1, cy + 2, c);
      canvas->fillTriangle(cx - 3, cy + h, cx + h / 2, cy - 2, cx - 1, cy - 2, c);
      break;

    case ICON_NONE:
    default:
      break;
  }
}
