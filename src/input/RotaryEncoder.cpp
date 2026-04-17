#include "input/RotaryEncoder.h"

namespace input {

RotaryEncoder::RotaryEncoder(const Config &config) : config_(config) {
  if (config_.stepsPerDetent == 0) {
    config_.stepsPerDetent = 4;
  }
}

void RotaryEncoder::begin() {
  if (config_.usePullup) {
    pinMode(config_.pinA, INPUT_PULLUP);
    pinMode(config_.pinB, INPUT_PULLUP);
  } else {
    pinMode(config_.pinA, INPUT);
    pinMode(config_.pinB, INPUT);
  }
  lastState_ = readState();
}

int8_t RotaryEncoder::update() {
  const uint8_t nextState = readState();
  if (nextState == lastState_) {
    return 0;
  }

  const int8_t delta = transitionDelta(lastState_, nextState);
  lastState_ = nextState;
  if (delta == 0) {
    return 0;
  }

  stepAccumulator_ += delta;
  if (stepAccumulator_ >= static_cast<int8_t>(config_.stepsPerDetent)) {
    stepAccumulator_ = 0;
    ++position_;
    return 1;
  }
  if (stepAccumulator_ <= -static_cast<int8_t>(config_.stepsPerDetent)) {
    stepAccumulator_ = 0;
    --position_;
    return -1;
  }
  return 0;
}

int32_t RotaryEncoder::position() const { return position_; }

int8_t RotaryEncoder::transitionDelta(uint8_t prevState, uint8_t nextState) {
  // Gray-code transition table for quadrature decoding.
  static constexpr int8_t kTable[16] = {
      0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0,
  };
  return kTable[(prevState << 2U) | nextState];
}

uint8_t RotaryEncoder::readState() const {
  const uint8_t a = digitalRead(config_.pinA) == HIGH ? 1U : 0U;
  const uint8_t b = digitalRead(config_.pinB) == HIGH ? 1U : 0U;
  return static_cast<uint8_t>((a << 1U) | b);
}

}  // namespace input
