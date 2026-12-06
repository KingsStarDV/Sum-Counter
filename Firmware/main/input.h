#pragma once
#include <Arduino.h>

// =====================================================
//  input.h : rotary encoder + 4 buttons -> simple events
//  Nothing else in the project reads these pins.
//  Call input_update() as often as possible (every loop).
// =====================================================

enum InputEvent : uint8_t {
  EVT_NONE = 0,
  EVT_ENC_LEFT,     // one click anticlockwise
  EVT_ENC_RIGHT,    // one click clockwise
  EVT_ENC_PRESS,    // short press of the encoder knob (fires on release)
  EVT_ENC_LONG,     // knob held for LONG_PRESS_MS (fires while still held)
  EVT_BTN1,         // SW1 pressed (fires instantly)  -> Maths
  EVT_BTN2,         // SW2 pressed (fires instantly)  -> Physics
  EVT_BTN3,         // SW3 pressed (fires instantly)  -> Chemistry
  EVT_BTN4,         // SW4 short press (fires on release) -> Back
  EVT_BTN4_LONG     // SW4 held for LONG_PRESS_MS -> e.g. jump straight to the clock
};

// used with input_isHeld()
enum InputButton : uint8_t {
  INBTN_ENC = 0,
  INBTN_1,
  INBTN_2,
  INBTN_3,
  INBTN_4,
  INBTN_COUNT
};

void input_init();                 // call once in setup()
void input_update();               // call every loop: debounces buttons, drains encoder steps

InputEvent input_getEvent();       // next event, or EVT_NONE if none waiting
bool       input_hasEvent();
void       input_clear();          // throw away all waiting events (e.g. on screen change)

bool input_isHeld(InputButton b);  // true while the button is physically down (debounced)

// True while the knob is being spun quickly. Screens can use it to
// step by 5 or 10 instead of 1 when setting a number.
bool input_encoderFast();

// Milliseconds since the last button press or knob movement.
// Use it for backlight dimming and auto-return to the clock.
unsigned long input_msSinceActivity();
