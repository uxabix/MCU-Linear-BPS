#pragma once

#include <Arduino.h>
#include <mbed.h>

#include "board/BoardDebugConfig.h"

#if BOARD_DEBUG_LED_ENABLE && BOARD_DEBUG_LED_USE_WS2812
#include <Adafruit_NeoPixel.h>
#endif

namespace board_debug {

#if BOARD_DEBUG_LED_ENABLE
inline void delayMsCompat(uint32_t ms) {
  rtos::ThisThread::sleep_for(std::chrono::milliseconds(ms));
}

constexpr uint8_t kStatusLedPin = BOARD_DEBUG_STATUS_LED_PIN;
constexpr bool kStatusLedActiveHigh = BOARD_DEBUG_STATUS_LED_ACTIVE_HIGH != 0;

inline void setStatusLed(bool on) {
#if BOARD_DEBUG_STATUS_LED_ENABLE
  digitalWrite(kStatusLedPin, (on == kStatusLedActiveHigh) ? HIGH : LOW);
#else
  (void)on;
#endif
}

inline void initStatusLed() {
#if BOARD_DEBUG_STATUS_LED_ENABLE
  pinMode(kStatusLedPin, OUTPUT);
  setStatusLed(false);
#endif
}

#if BOARD_DEBUG_LED_USE_WS2812
constexpr uint8_t kWs2812Pin = BOARD_DEBUG_WS2812_PIN;
constexpr uint8_t kWs2812Brightness = BOARD_DEBUG_WS2812_BRIGHTNESS;

inline Adafruit_NeoPixel &pixel() {
  static Adafruit_NeoPixel led(1, kWs2812Pin, NEO_GRB + NEO_KHZ800);
  return led;
}

inline void rawPinProbeBurst() {
  // Direct GPIO square-wave probe on WS2812 data pin.
  // Use this to verify pin activity with oscilloscope independently of NeoPixel code.
  pinMode(kWs2812Pin, OUTPUT);
  for (uint32_t i = 0; i < 20000; ++i) {
    digitalWrite(kWs2812Pin, HIGH);
    delayMicroseconds(20);
    digitalWrite(kWs2812Pin, LOW);
    delayMicroseconds(20);
  }
}

inline void setColor(bool red, bool green, bool blue) {
  pixel().setPixelColor(0, pixel().Color(red ? 255 : 0, green ? 255 : 0,
                                         blue ? 255 : 0));
  pixel().show();
}

inline void init() {
  initStatusLed();
  pixel().begin();
  pixel().setBrightness(kWs2812Brightness);
  pixel().clear();
  pixel().show();
  setStatusLed(false);
}
#else
constexpr uint8_t kPinR = BOARD_DEBUG_LED_PIN_R;
constexpr uint8_t kPinG = BOARD_DEBUG_LED_PIN_G;
constexpr uint8_t kPinB = BOARD_DEBUG_LED_PIN_B;
constexpr bool kActiveHigh = BOARD_DEBUG_LED_ACTIVE_HIGH != 0;

inline void writeChannel(uint8_t pin, bool on) {
  if (pin == 0xFF) {
    return;
  }
  digitalWrite(pin, (on == kActiveHigh) ? HIGH : LOW);
}

inline void setColor(bool red, bool green, bool blue) {
  writeChannel(kPinR, red);
  writeChannel(kPinG, green);
  writeChannel(kPinB, blue);
}

inline void init() {
  initStatusLed();
  if (kPinR != 0xFF) {
    pinMode(kPinR, OUTPUT);
  }
  if (kPinG != 0xFF) {
    pinMode(kPinG, OUTPUT);
  }
  if (kPinB != 0xFF) {
    pinMode(kPinB, OUTPUT);
  }
  setColor(false, false, false);
  setStatusLed(false);
}

inline void rawPinProbeBurst() {
  // Fallback probe on R channel pin in discrete-RGB mode.
  if (kPinR == 0xFF) {
    return;
  }
  pinMode(kPinR, OUTPUT);
  for (uint32_t i = 0; i < 20000; ++i) {
    digitalWrite(kPinR, HIGH);
    delayMicroseconds(20);
    digitalWrite(kPinR, LOW);
    delayMicroseconds(20);
  }
}
#endif

inline void fastStartupBlink() {
  // Fast magenta blink for boot-stage diagnostics.
  for (uint8_t i = 0; i < 8; ++i) {
    setStatusLed(true);
    setColor(true, false, true);
    delayMsCompat(60);
    setStatusLed(false);
    setColor(false, false, false);
    delayMsCompat(60);
  }
}

inline void slowHeartbeat() {
  static uint32_t lastToggleMs = 0;
  static bool state = false;
  const uint32_t now = millis();
  if (now - lastToggleMs < 500) {
    return;
  }

  lastToggleMs = now;
  state = !state;
  setStatusLed(state);
  if (state) {
    // Slow green pulse during normal runtime.
    setColor(false, true, false);
  } else {
    setColor(false, false, false);
  }
}
#else
inline void init() {}
inline void rawPinProbeBurst() {}
inline void fastStartupBlink() {}
inline void slowHeartbeat() {}
#endif

}  // namespace board_debug

