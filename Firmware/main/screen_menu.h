#pragma once
#include "input.h"

void screen_menu_enter();                      // screen just opened
void screen_menu_leave();                      // screen is closing
bool screen_menu_update();                     // every loop; true if a redraw is needed
void screen_menu_draw(bool full);              // always repaints everything (the menu is cheap to draw)
bool screen_menu_handleEvent(InputEvent e);    // true if the event was used
