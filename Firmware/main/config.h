#pragma once

// =====================================================
//  config.h : every pin number and constant lives here
//  If you rewire something, change it ONLY in this file.
// =====================================================

// ---------- TFT display: ST7789V 2.0" SPI (SPI0) ----------
constexpr int PIN_TFT_SCK  = 18;
constexpr int PIN_TFT_MOSI = 19;   // labelled "SDA" on the display
constexpr int PIN_TFT_DC   = 16;
constexpr int PIN_TFT_RST  = 17;
constexpr int PIN_TFT_CS   = 15;   // set to -1 if your module has no CS pin
constexpr int PIN_TFT_BL   = 20;   // backlight, driven through a PNP transistor

// PNP transistor means the logic is INVERTED:
// pin LOW  = backlight ON, pin HIGH = backlight OFF
constexpr int BL_ON  = 0;   // LOW
constexpr int BL_OFF = 1;   // HIGH

// The panel's native size is 240 wide x 320 tall (portrait).
constexpr int TFT_NATIVE_WIDTH  = 240;
constexpr int TFT_NATIVE_HEIGHT = 320;

// Rotation: 0 = portrait, 1 = landscape, 2 = portrait flipped, 3 = landscape flipped
// A clock usually looks best in landscape. Change this if the screen is the wrong way up.
constexpr int TFT_ROTATION = 1;

// Size you actually draw on, after rotation (landscape = 320 x 240)
constexpr int TFT_WIDTH  = (TFT_ROTATION % 2 == 0) ? TFT_NATIVE_WIDTH  : TFT_NATIVE_HEIGHT;
constexpr int TFT_HEIGHT = (TFT_ROTATION % 2 == 0) ? TFT_NATIVE_HEIGHT : TFT_NATIVE_WIDTH;

// SPI speed in Hz. 40 MHz is usually fine on short wires; lower it if you see glitches.
constexpr unsigned long TFT_SPI_HZ = 40000000;

// ---------- Rotary encoder ----------
constexpr int PIN_ENC_A   = 5;
constexpr int PIN_ENC_B   = 6;
constexpr int PIN_ENC_BTN = 7;     // "S1", the push button on the encoder

// ---------- Push buttons ----------
constexpr int PIN_SW1 = 1;         // Maths counter
constexpr int PIN_SW2 = 2;         // Physics counter
constexpr int PIN_SW3 = 3;         // Chemistry counter
constexpr int PIN_SW4 = 4;         // Back button

// Buttons connect the pin to GND when pressed (using internal pull-ups).
// If yours are wired the other way, swap these.
constexpr int BTN_PRESSED  = 0;    // LOW when pressed
constexpr int BTN_RELEASED = 1;

// ---------- DS1302 RTC ----------
constexpr int PIN_RTC_CLK = 23;
constexpr int PIN_RTC_DAT = 24;
constexpr int PIN_RTC_RST = 25;    // called CE on some DS1302 modules

// ---------- Input timing ----------
constexpr unsigned long DEBOUNCE_MS   = 25;    // ignore button bounce shorter than this
constexpr unsigned long LONG_PRESS_MS = 800;   // hold this long = long press

// ---------- Sum counter ----------
constexpr int NUM_SUBJECTS = 3;                // MATH, PHY, CHEM
constexpr int MAX_HISTORY  = 200;              // max saved history entries

// ---------- Screen refresh ----------
constexpr unsigned long CLOCK_REFRESH_MS = 200;  // how often the clock screen updates

// ---------- Encoder behaviour ----------
constexpr int  ENC_STEPS_PER_DETENT = 4;      // most encoders: 4. If one click moves 2 steps, use 2
constexpr bool ENC_REVERSE          = false;  // set true if turning clockwise goes "left"

// ---------- App behaviour ----------
constexpr unsigned long IDLE_DIM_MS     = 30000;    // dim the backlight after this much inactivity
constexpr unsigned long MENU_TIMEOUT_MS = 120000;   // menu/settings/sums return to the clock after this
constexpr int           BRIGHT_PERCENT  = 100;      // normal backlight level
constexpr int           DIM_PERCENT     = 15;       // dimmed backlight level
constexpr unsigned long TOAST_MS        = 1200;     // how long a pop-up stays
