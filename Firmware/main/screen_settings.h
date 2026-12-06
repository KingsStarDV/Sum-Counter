#pragma once
#include "input.h"

void screen_settings_enter();                      // screen just opened
void screen_settings_leave();                      // screen is closing
bool screen_settings_update();                     // every loop; true if a redraw is needed
void screen_settings_draw(bool full);              // full = repaint everything, else only what changed
bool screen_settings_handleEvent(InputEvent e);    // true if the event was used
