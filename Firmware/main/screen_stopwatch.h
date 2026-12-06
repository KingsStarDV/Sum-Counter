#pragma once
#include "input.h"

void screen_stopwatch_enter();                      // screen just opened
void screen_stopwatch_leave();                      // screen is closing
bool screen_stopwatch_update();                     // every loop; true if a redraw is needed
void screen_stopwatch_draw(bool full);              // full = repaint everything, else only what changed
bool screen_stopwatch_handleEvent(InputEvent e);    // true if the event was used
