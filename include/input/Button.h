#pragma once

#include <Arduino.h>

namespace input {

enum class ButtonEventType : uint8_t {
  None = 0,
  Pressed,
  Released,
  Clicked,
  LongPressed,
};

class Button {
 public:
  struct Config {
    uint8_t pin;
    bool activeLow;
    bool usePullup;
    uint16_t debounceMs;
    uint16_t clickMaxMs;
    uint16_t longPressMs;
  };

  explicit Button(const Config &config);

  void begin();
  ButtonEventType update();
  bool isPressed() const;

 private:
  bool readRawLevel() const;

  Config config_;
  bool stablePressed_{false};
  bool lastRawPressed_{false};
  uint32_t lastDebounceMs_{0};
  uint32_t pressedAtMs_{0};
  bool longPressEmitted_{false};
};

}  // namespace input
