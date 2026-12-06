#pragma once
#include <Arduino.h>

// =====================================================
//  settings_store.h : saved user settings (survive power-off)
//  Currently: 12h / 24h display. Easy to extend later.
// =====================================================

void settings_init();                 // mounts LittleFS and loads settings

bool settings_use24h();               // true = 24-hour display
void settings_setUse24h(bool on);     // saves immediately

// Display helpers (pure functions, used by every screen that shows time)
uint8_t     settings_displayHour(uint8_t hour24);   // 0-23 in 24h mode, 1-12 in 12h mode
const char *settings_ampm(uint8_t hour24);          // "AM" / "PM" in 12h mode, "" in 24h mode

// Shared with sum_store: false if the flash filesystem is not available
bool settings_fsOk();
