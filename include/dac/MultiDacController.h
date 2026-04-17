#pragma once

#include <Arduino.h>

#include "dac/DacChannel.h"

namespace dac {

class MultiDacController {
 public:
  MultiDacController(DacChannel **channels, size_t channelCount);

  bool begin();

  size_t channelCount() const;
  size_t activeIndex() const;
  uint8_t activeDigitIndex() const;
  uint16_t activeDigitWeight() const;

  DacChannel *activeChannel();
  const DacChannel *activeChannel() const;
  DacChannel *channel(size_t index);
  const DacChannel *channel(size_t index) const;

  void selectNextChannel();
  void selectPreviousChannel();
  void selectNextDigit();
  void selectPreviousDigit();

  bool adjustActiveByDigitSteps(int8_t steps);

 private:
  static uint16_t pow10(uint8_t exponent);

  DacChannel **channels_;
  size_t channelCount_{0};
  size_t activeIndex_{0};
  uint8_t activeDigitIndex_{0};
};

}  // namespace dac
