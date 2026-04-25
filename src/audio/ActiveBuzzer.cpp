#include "audio/ActiveBuzzer.h"

namespace audio {

ActiveBuzzer::ActiveBuzzer(const Config &config) : config_(config) {}

void ActiveBuzzer::begin() {
  pinMode(config_.pin, OUTPUT);
  stop();
}

void ActiveBuzzer::stop() {
  playing_ = false;
  outputOn_ = false;
  remainingBeeps_ = 0;
  nextSwitchMs_ = 0;
  setOutput(false);
}

void ActiveBuzzer::beep(uint16_t durationMs) {
  BuzzerPattern pattern{};
  pattern.onMs = durationMs;
  pattern.offMs = 0;
  pattern.repeats = 1;
  playPattern(pattern);
}

void ActiveBuzzer::playPattern(const BuzzerPattern &pattern) {
  if (pattern.repeats == 0 || pattern.onMs == 0) {
    stop();
    return;
  }

  playing_ = true;
  outputOn_ = true;
  remainingBeeps_ = pattern.repeats;
  onMs_ = pattern.onMs;
  offMs_ = pattern.offMs;
  nextSwitchMs_ = millis() + onMs_;
  setOutput(true);
}

void ActiveBuzzer::update() {
  if (!playing_) {
    return;
  }

  const uint32_t now = millis();
  if (static_cast<int32_t>(now - nextSwitchMs_) < 0) {
    return;
  }

  if (outputOn_) {
    setOutput(false);
    outputOn_ = false;
    if (remainingBeeps_ > 0) {
      --remainingBeeps_;
    }
    if (remainingBeeps_ == 0 || offMs_ == 0) {
      playing_ = false;
      return;
    }
    nextSwitchMs_ = now + offMs_;
    return;
  }

  outputOn_ = true;
  nextSwitchMs_ = now + onMs_;
  setOutput(true);
}

bool ActiveBuzzer::isPlaying() const { return playing_; }

void ActiveBuzzer::setOutput(bool on) {
  digitalWrite(config_.pin, (on == config_.activeHigh) ? HIGH : LOW);
}

}  // namespace audio
