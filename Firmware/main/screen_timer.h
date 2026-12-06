#pragma once
#include "input.h"

void screen_timer_enter();                      // screen just opened
void screen_timer_leave();                      // screen is closing
bool screen_timer_update();                     // every loop; true if a redraw is needed
void screen_timer_draw(bool full);              // full = repaint everything, else only what changed
bool screen_timer_handleEvent(InputEvent e);    // true if the event was used
