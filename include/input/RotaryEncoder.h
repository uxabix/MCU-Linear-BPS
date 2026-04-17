#pragma once

#include <Arduino.h>

namespace input {

class RotaryEncoder {
 public:
  struct Config {
    uint8_t pinA;
    uint8_t pinB;
    bool usePullup;
    uint8_t stepsPerDetent;
  };

  explicit RotaryEncoder(const Config &config);

  void begin();
  int8_t update();
  int32_t position() const;

 private:
  static int8_t transitionDelta(uint8_t prevState, uint8_t nextState);
  uint8_t readState() const;

  Config config_;
  uint8_t lastState_{0};
  int8_t stepAccumulator_{0};
  int32_t position_{0};
};

}  // namespace input
