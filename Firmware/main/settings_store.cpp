#include "settings_store.h"
#include <LittleFS.h>

static const char    *SETTINGS_PATH = "/settings.bin";
static const uint32_t SETTINGS_MAGIC = 0x53455431;   // 'SET1'

// The file holds a magic number, the value, and the value inverted.
// If the three do not agree the file is treated as damaged.
struct SettingsFile {
  uint32_t magic;
  uint8_t  use24h;
  uint8_t  use24hInv;
  uint16_t reserved;
};

static bool s_fsOk = false;
static bool s_use24h = false;     // default: 12-hour display

bool settings_fsOk() {
  return s_fsOk;
}

static void save() {
  if (!s_fsOk) return;

  SettingsFile f;
  f.magic     = SETTINGS_MAGIC;
  f.use24h    = s_use24h ? 1 : 0;
  f.use24hInv = s_use24h ? 0 : 1;
  f.reserved  = 0;

  File file = LittleFS.open(SETTINGS_PATH, "w");
  if (!file) return;
  file.write((const uint8_t *)&f, sizeof(f));
  file.close();
}

static void load() {
  if (!s_fsOk) return;

  File file = LittleFS.open(SETTINGS_PATH, "r");
  if (!file) return;                       // first boot: keep defaults

  SettingsFile f;
  size_t n = file.read((uint8_t *)&f, sizeof(f));
  file.close();

  if (n != sizeof(f)) return;
  if (f.magic != SETTINGS_MAGIC) return;
  if (f.use24h > 1 || f.use24hInv != (uint8_t)(1 - f.use24h)) return;

  s_use24h = (f.use24h == 1);
}

void settings_init() {
  // On a fresh board the core formats the filesystem automatically.
  s_fsOk = LittleFS.begin();
  if (!s_fsOk) Serial.println("settings: LittleFS not available (check Tools > Flash Size)");
  load();
}

bool settings_use24h() {
  return s_use24h;
}

void settings_setUse24h(bool on) {
  if (on == s_use24h) return;
  s_use24h = on;
  save();
}

uint8_t settings_displayHour(uint8_t hour24) {
  if (s_use24h) return hour24;
  uint8_t h = hour24 % 12;
  return (h == 0) ? 12 : h;
}

const char *settings_ampm(uint8_t hour24) {
  if (s_use24h) return "";
  return (hour24 >= 12) ? "PM" : "AM";
}
