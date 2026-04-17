#include "input/Button.h"

namespace input {

Button::Button(const Config &config) : config_(config) {
  if (config_.debounceMs == 0) {
    config_.debounceMs = 15;
  }
  if (config_.clickMaxMs == 0) {
    config_.clickMaxMs = 400;
  }
  if (config_.longPressMs == 0) {
    config_.longPressMs = 800;
  }
}

void Button::begin() {
  if (config_.usePullup) {
    pinMode(config_.pin, INPUT_PULLUP);
  } else {
    pinMode(config_.pin, INPUT);
  }

  stablePressed_ = readRawLevel();
  lastRawPressed_ = stablePressed_;
  lastDebounceMs_ = millis();
  if (stablePressed_) {
    pressedAtMs_ = lastDebounceMs_;
  }
  longPressEmitted_ = false;
}

ButtonEventType Button::update() {
  const bool rawPressed = readRawLevel();
  const uint32_t now = millis();

  if (rawPressed != lastRawPressed_) {
    lastRawPressed_ = rawPressed;
    lastDebounceMs_ = now;
  }

  if (stablePressed_ == rawPressed) {
    if (stablePressed_ && !longPressEmitted_ &&
        (now - pressedAtMs_ >= config_.longPressMs)) {
      longPressEmitted_ = true;
      return ButtonEventType::LongPressed;
    }
    return ButtonEventType::None;
  }

  if (now - lastDebounceMs_ < config_.debounceMs) {
    return ButtonEventType::None;
  }

  stablePressed_ = rawPressed;
  if (stablePressed_) {
    pressedAtMs_ = now;
    longPressEmitted_ = false;
    // Final click/long-press decision is deferred until button release.
    return ButtonEventType::None;
  }

  const uint32_t holdMs = now - pressedAtMs_;
  if (!longPressEmitted_ && holdMs >= config_.longPressMs) {
    longPressEmitted_ = true;
    return ButtonEventType::LongPressed;
  }
  if (!longPressEmitted_ && holdMs <= config_.clickMaxMs) {
    return ButtonEventType::Clicked;
  }
  return ButtonEventType::Released;
}

bool Button::isPressed() const { return stablePressed_; }

bool Button::readRawLevel() const {
  const bool levelHigh = digitalRead(config_.pin) == HIGH;
  return config_.activeLow ? !levelHigh : levelHigh;
}

}  // namespace input
