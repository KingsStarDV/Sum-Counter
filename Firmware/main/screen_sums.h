#pragma once
#include "input.h"

void screen_sums_enter();                      // screen just opened
void screen_sums_leave();                      // screen is closing
bool screen_sums_update();                     // every loop; true if a redraw is needed
void screen_sums_draw(bool full);              // full = repaint everything, else only what changed
bool screen_sums_handleEvent(InputEvent e);    // true if the event was used
