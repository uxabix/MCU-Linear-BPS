#pragma once

#include <Arduino.h>

namespace audio {

struct BuzzerPattern {
  uint16_t onMs{80};
  uint16_t offMs{80};
  uint8_t repeats{1};
};

class ActiveBuzzer {
 public:
  struct Config {
    uint8_t pin;
    bool activeHigh{true};
  };

  explicit ActiveBuzzer(const Config &config);

  void begin();
  void stop();
  void beep(uint16_t durationMs);
  void playPattern(const BuzzerPattern &pattern);
  void update();
  bool isPlaying() const;

 private:
  void setOutput(bool on);

  Config config_;
  bool playing_{false};
  bool outputOn_{false};
  uint8_t remainingBeeps_{0};
  uint16_t onMs_{0};
  uint16_t offMs_{0};
  uint32_t nextSwitchMs_{0};
};

}  // namespace audio
