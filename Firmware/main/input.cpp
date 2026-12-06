#include "input.h"
#include "config.h"

// =====================================================
//  Event queue (small ring buffer)
// =====================================================

static const uint8_t QUEUE_SIZE = 24;
static InputEvent s_queue[QUEUE_SIZE];
static uint8_t s_qHead = 0;     // next slot to write
static uint8_t s_qTail = 0;     // next slot to read

static unsigned long s_lastActivityMs = 0;

static void markActivity() {
  s_lastActivityMs = millis();
}

static void pushEvent(InputEvent e) {
  uint8_t next = (uint8_t)((s_qHead + 1) % QUEUE_SIZE);
  if (next == s_qTail) return;      // queue full: drop the new event
  s_queue[s_qHead] = e;
  s_qHead = next;
  markActivity();
}

bool input_hasEvent() {
  return s_qHead != s_qTail;
}

InputEvent input_getEvent() {
  if (s_qHead == s_qTail) return EVT_NONE;
  InputEvent e = s_queue[s_qTail];
  s_qTail = (uint8_t)((s_qTail + 1) % QUEUE_SIZE);
  return e;
}

void input_clear() {
  s_qTail = s_qHead;
}

unsigned long input_msSinceActivity() {
  return millis() - s_lastActivityMs;
}

// =====================================================
//  Rotary encoder (interrupt driven quadrature decoder)
// =====================================================
// Each pin change gives -1, 0 or +1 from this table. It is indexed by
// (previous AB state << 2) | current AB state. Impossible jumps
// (contact bounce) give 0 and are ignored, which filters noise.

static const int8_t ENC_TABLE[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

static volatile uint8_t  s_prevAB = 0;
static volatile int8_t   s_encAcc = 0;         // partial steps inside one click
static volatile int16_t  s_encPending = 0;     // whole clicks waiting to be turned into events
static volatile uint32_t s_lastDetentUs = 0;
static volatile uint32_t s_detentGapUs = 1000000;

static void encoderISR() {
  uint8_t cur = (uint8_t)((digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B));
  uint8_t idx = (uint8_t)((s_prevAB << 2) | cur);
  s_prevAB = cur;

  int8_t d = ENC_TABLE[idx];
  if (d == 0) return;

  s_encAcc += d;

  int8_t clicks = 0;
  if (s_encAcc >= ENC_STEPS_PER_DETENT)       { s_encAcc = 0; clicks = 1; }
  else if (s_encAcc <= -ENC_STEPS_PER_DETENT) { s_encAcc = 0; clicks = -1; }

  if (clicks != 0) {
    s_encPending += clicks;
    uint32_t now = micros();
    s_detentGapUs = now - s_lastDetentUs;
    s_lastDetentUs = now;
  }
}

bool input_encoderFast() {
  noInterrupts();
  uint32_t last = s_lastDetentUs;
  uint32_t gap  = s_detentGapUs;
  interrupts();
  // fast = this click came shortly after the previous one, and it was recent
  return (micros() - last) < 80000UL && gap < 35000UL;
}

// =====================================================
//  Buttons (polled, debounced)
// =====================================================

struct ButtonState {
  uint8_t       pin;
  bool          hasLong;       // does this button have a long-press action?
  InputEvent    shortEvent;
  InputEvent    longEvent;
  bool          rawDown;       // latest raw reading (true = pressed)
  bool          stableDown;    // debounced state
  unsigned long lastChangeMs;  // when raw last changed
  unsigned long pressStartMs;  // when the debounced press began
  bool          longFired;
};

static ButtonState s_btn[INBTN_COUNT] = {
  // pin          hasLong  short event       long event       raw    stable  chg pressStart longFired
  { PIN_ENC_BTN,  true,    EVT_ENC_PRESS,    EVT_ENC_LONG,    false, false,  0,  0,         false },
  { PIN_SW1,      false,   EVT_BTN1,         EVT_NONE,        false, false,  0,  0,         false },
  { PIN_SW2,      false,   EVT_BTN2,         EVT_NONE,        false, false,  0,  0,         false },
  { PIN_SW3,      false,   EVT_BTN3,         EVT_NONE,        false, false,  0,  0,         false },
  { PIN_SW4,      true,    EVT_BTN4,         EVT_BTN4_LONG,   false, false,  0,  0,         false },
};

bool input_isHeld(InputButton b) {
  if (b >= INBTN_COUNT) return false;
  return s_btn[b].stableDown;
}

static void updateButton(ButtonState &b, unsigned long now) {
  bool raw = (digitalRead(b.pin) == BTN_PRESSED);

  // restart the debounce timer whenever the raw reading flips
  if (raw != b.rawDown) {
    b.rawDown = raw;
    b.lastChangeMs = now;
  }

  // accept the new state only after it has stayed the same long enough
  if (raw != b.stableDown && (now - b.lastChangeMs) >= DEBOUNCE_MS) {
    b.stableDown = raw;

    if (raw) {
      // ---- just pressed ----
      b.pressStartMs = now;
      b.longFired = false;
      markActivity();                       // even a press that makes no event wakes the screen
      if (!b.hasLong) pushEvent(b.shortEvent);   // simple buttons fire instantly
    } else {
      // ---- just released ----
      if (b.hasLong && !b.longFired) pushEvent(b.shortEvent);   // short press fires on release
    }
  }

  // ---- held long enough ----
  if (b.hasLong && b.stableDown && !b.longFired &&
      (now - b.pressStartMs) >= LONG_PRESS_MS) {
    b.longFired = true;
    pushEvent(b.longEvent);
  }
}

// =====================================================
//  Public functions
// =====================================================

void input_init() {
  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP);

  for (int i = 0; i < INBTN_COUNT; i++) {
    pinMode(s_btn[i].pin, INPUT_PULLUP);
  }

  // take the starting position of the encoder before turning interrupts on
  s_prevAB = (uint8_t)((digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B));
  s_encAcc = 0;
  s_encPending = 0;
  s_lastDetentUs = micros();

  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), encoderISR, CHANGE);

  // start every button in its current real state, so a button that is
  // physically held during boot does not create a fake press
  unsigned long now = millis();
  for (int i = 0; i < INBTN_COUNT; i++) {
    bool down = (digitalRead(s_btn[i].pin) == BTN_PRESSED);
    s_btn[i].rawDown = down;
    s_btn[i].stableDown = down;
    s_btn[i].lastChangeMs = now;
    s_btn[i].pressStartMs = now;
    s_btn[i].longFired = down;     // a held-at-boot button must not fire a long press
  }

  s_qHead = s_qTail = 0;
  markActivity();
}

void input_update() {
  unsigned long now = millis();

  // ---- encoder: turn waiting clicks into events ----
  noInterrupts();
  int16_t pending = s_encPending;
  s_encPending = 0;
  interrupts();

  if (ENC_REVERSE) pending = -pending;

  // cap per call, so one wild spin cannot flood the queue
  if (pending > 8)  pending = 8;
  if (pending < -8) pending = -8;

  while (pending > 0) { pushEvent(EVT_ENC_RIGHT); pending--; }
  while (pending < 0) { pushEvent(EVT_ENC_LEFT);  pending++; }

  // ---- buttons ----
  for (int i = 0; i < INBTN_COUNT; i++) {
    updateButton(s_btn[i], now);
  }
}
