#include "sum_store.h"
#include "settings_store.h"      // for settings_fsOk()
#include <LittleFS.h>
#include <string.h>

static const char    *FILE_PATH = "/sums.bin";
static const char    *TMP_PATH  = "/sums.tmp";
static const uint32_t FILE_MAGIC = 0x53554D31;           // 'SUM1'
static const unsigned long SAVE_DELAY_MS = 3000;         // wait this long after the last change
static const unsigned long RETRY_DELAY_MS = 10000;       // if a save fails, try again after this

struct FileHeader {
  uint32_t magic;
  uint16_t count;        // number of day records
  uint16_t recSize;      // sizeof(SumDay), detects a changed layout
  uint32_t crc;          // CRC32 of all day records
};

static SumDay        s_days[MAX_HISTORY];    // oldest first, sorted by date
static int           s_count = 0;
static bool          s_dirty = false;
static unsigned long s_saveAtMs = 0;

static const char *NAMES[NUM_SUBJECTS]  = { "Maths", "Physics", "Chemistry" };
static const char *SHORTS[NUM_SUBJECTS] = { "MATH",  "PHY",     "CHEM" };

// =====================================================
//  Helpers
// =====================================================

static uint32_t crc32(const uint8_t *data, size_t len) {
  uint32_t crc = 0xFFFFFFFFUL;
  while (len--) {
    crc ^= *data++;
    for (int k = 0; k < 8; k++) {
      if (crc & 1) crc = (crc >> 1) ^ 0xEDB88320UL;
      else         crc >>= 1;
    }
  }
  return ~crc;
}

static uint32_t dayKey(uint16_t y, uint8_t m, uint8_t d) {
  return (uint32_t)y * 10000UL + (uint32_t)m * 100UL + d;
}

static uint32_t dayKey(const SumDay &s) {
  return dayKey(s.year, s.month, s.day);
}

static void markDirty() {
  s_dirty = true;
  s_saveAtMs = millis() + SAVE_DELAY_MS;
}

// Newest-first index -> position in the array
static int arrayIndex(int i) {
  return s_count - 1 - i;
}

static bool validIndex(int i) {
  return i >= 0 && i < s_count;
}

// =====================================================
//  Saving and loading
// =====================================================

static bool saveNow() {
  if (!settings_fsOk()) { s_dirty = false; return false; }   // no filesystem: RAM only

  FileHeader h;
  h.magic   = FILE_MAGIC;
  h.count   = (uint16_t)s_count;
  h.recSize = (uint16_t)sizeof(SumDay);
  h.crc     = crc32((const uint8_t *)s_days, (size_t)s_count * sizeof(SumDay));

  // Write to a temporary file first, then swap it in. If power is lost
  // halfway, the old file is still intact.
  File f = LittleFS.open(TMP_PATH, "w");
  if (!f) return false;

  size_t bodyLen = (size_t)s_count * sizeof(SumDay);
  size_t w1 = f.write((const uint8_t *)&h, sizeof(h));
  size_t w2 = (bodyLen > 0) ? f.write((const uint8_t *)s_days, bodyLen) : 0;
  f.close();

  if (w1 != sizeof(h) || w2 != bodyLen) {
    LittleFS.remove(TMP_PATH);
    return false;
  }

  if (!LittleFS.rename(TMP_PATH, FILE_PATH)) {
    LittleFS.remove(FILE_PATH);                 // fallback if rename cannot overwrite
    if (!LittleFS.rename(TMP_PATH, FILE_PATH)) return false;
  }

  s_dirty = false;
  return true;
}

static void loadFromFlash() {
  s_count = 0;
  if (!settings_fsOk()) return;

  File f = LittleFS.open(FILE_PATH, "r");
  if (!f) return;                                // first boot: no history yet

  FileHeader h;
  if (f.read((uint8_t *)&h, sizeof(h)) != sizeof(h)) { f.close(); return; }
  if (h.magic != FILE_MAGIC || h.recSize != sizeof(SumDay) || h.count > MAX_HISTORY) {
    f.close();
    return;
  }

  size_t bodyLen = (size_t)h.count * sizeof(SumDay);
  if (bodyLen > 0 && f.read((uint8_t *)s_days, bodyLen) != bodyLen) { f.close(); return; }
  f.close();

  if (crc32((const uint8_t *)s_days, bodyLen) != h.crc) return;   // damaged: start empty

  // sanity check every record, so a corrupt file can never crash the screens
  for (int i = 0; i < h.count; i++) {
    const SumDay &d = s_days[i];
    if (d.month < 1 || d.month > 12 || d.day < 1 || d.day > 31) return;
    for (int s = 0; s < NUM_SUBJECTS; s++) if (d.count[s] > SUM_MAX_COUNT) return;
    if (i > 0 && dayKey(s_days[i - 1]) >= dayKey(d)) return;      // must be strictly increasing
  }

  s_count = h.count;
}

// =====================================================
//  Finding / creating a day record
// =====================================================

// Returns the array position of the record for this date, creating it
// (in date order) if needed. Returns -1 only if the history is full and
// the date is older than everything stored.
static int findOrCreate(uint16_t year, uint8_t month, uint8_t day) {
  uint32_t key = dayKey(year, month, day);

  int pos = s_count;                       // where a new record would be inserted
  while (pos > 0) {
    uint32_t k = dayKey(s_days[pos - 1]);
    if (k == key) return pos - 1;          // found
    if (k < key) break;
    pos--;
  }

  if (s_count == MAX_HISTORY) {
    if (pos == 0) return -1;               // older than all stored days: refuse
    memmove(&s_days[0], &s_days[1], (size_t)(s_count - 1) * sizeof(SumDay));
    pos--;
    s_count--;
  }

  memmove(&s_days[pos + 1], &s_days[pos], (size_t)(s_count - pos) * sizeof(SumDay));
  memset(&s_days[pos], 0, sizeof(SumDay));
  s_days[pos].year  = year;
  s_days[pos].month = month;
  s_days[pos].day   = day;
  s_count++;
  return pos;
}

// =====================================================
//  Public functions
// =====================================================

void sum_init() {
  loadFromFlash();
  s_dirty = false;
}

void sum_update() {
  if (s_dirty && (long)(millis() - s_saveAtMs) >= 0) {
    if (!saveNow()) s_saveAtMs = millis() + RETRY_DELAY_MS;   // failed: try again later
  }
}

void sum_flush() {
  if (s_dirty) saveNow();
}

const char *sum_subjectName(int subject) {
  if (subject < 0 || subject >= NUM_SUBJECTS) return "?";
  return NAMES[subject];
}

const char *sum_subjectShort(int subject) {
  if (subject < 0 || subject >= NUM_SUBJECTS) return "?";
  return SHORTS[subject];
}

int sum_add(int subject, const RtcTime &when) {
  if (subject < 0 || subject >= NUM_SUBJECTS) return 0;
  int idx = findOrCreate(when.year, when.month, when.day);
  if (idx < 0) return 0;

  if (s_days[idx].count[subject] < SUM_MAX_COUNT) s_days[idx].count[subject]++;
  markDirty();
  return s_days[idx].count[subject];
}

int sum_countToday(int subject, const RtcTime &today) {
  if (subject < 0 || subject >= NUM_SUBJECTS || s_count == 0) return 0;
  const SumDay &last = s_days[s_count - 1];   // today, if it exists, is the newest unless the date was set back
  uint32_t key = dayKey(today.year, today.month, today.day);
  for (int i = s_count - 1; i >= 0; i--) {
    uint32_t k = dayKey(s_days[i]);
    if (k == key) return s_days[i].count[subject];
    if (k < key) break;
  }
  (void)last;
  return 0;
}

uint32_t sum_total(int subject) {
  if (subject < 0 || subject >= NUM_SUBJECTS) return 0;
  uint32_t total = 0;
  for (int i = 0; i < s_count; i++) total += s_days[i].count[subject];
  return total;
}

int sum_dayCount() {
  return s_count;
}

bool sum_getDay(int i, SumDay &out) {
  if (!validIndex(i)) return false;
  out = s_days[arrayIndex(i)];
  return true;
}

bool sum_setCount(int i, int subject, int value) {
  if (!validIndex(i) || subject < 0 || subject >= NUM_SUBJECTS) return false;
  if (value < 0) value = 0;
  if (value > SUM_MAX_COUNT) value = SUM_MAX_COUNT;
  s_days[arrayIndex(i)].count[subject] = (uint16_t)value;
  markDirty();
  return true;
}

bool sum_deleteDay(int i) {
  if (!validIndex(i)) return false;
  int a = arrayIndex(i);
  memmove(&s_days[a], &s_days[a + 1], (size_t)(s_count - a - 1) * sizeof(SumDay));
  s_count--;
  markDirty();
  return true;
}

void sum_clearAll() {
  s_count = 0;
  markDirty();
}
