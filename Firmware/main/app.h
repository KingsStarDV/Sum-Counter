#pragma once
#include <Arduino.h>
#include "config.h"

// =====================================================
//  app.h : screen manager (the "parent" of all screens)
//  Only this file knows about every screen.
// =====================================================

enum ScreenId : uint8_t {
  SCREEN_CLOCK = 0,
  SCREEN_MENU,
  SCREEN_TIMER,
  SCREEN_STOPWATCH,
  SCREEN_SETTINGS,
  SCREEN_SUMS,
  SCREEN_COUNT
};

void app_init();     // call once in setup()
void app_update();   // call every loop

// ---------- navigation (screens call these) ----------
void     app_goto(ScreenId id);      // switch screen (also clears waiting input events)
void     app_back();                 // go to the current screen's parent
ScreenId app_currentScreen();

// ---------- drawing control (screens call these) ----------
void app_requestRedraw();            // ask for a full redraw on the next frame

// Inside draw(false): after repainting only part of the canvas, call this
// with the rectangle that changed so only that area is sent to the display.
// Call it several times if you changed several areas. If you never call it,
// the whole screen is sent.
void app_flushRegion(int x, int y, int w, int h);

// ---------- pop-up message (any file may call this) ----------
void app_toast(const char *text, uint16_t color, unsigned long ms = TOAST_MS);
