#pragma once

#include <Arduino.h>

#include "dac/IDacDeviceDriver.h"

namespace dac {

class DacChannel {
 public:
  struct Config {
    const char *name;
    IDacDeviceDriver &driver;
    uint16_t startupCode;
  };

  explicit DacChannel(const Config &config);

  bool begin();

  const char *name() const;
  uint16_t code() const;
  float voltage() const;
  float percent() const;
  uint16_t maxCode() const;
  uint8_t digitsCount() const;

  bool setCode(uint16_t code);
  bool setVoltage(float volts);
  bool setPercent(float percent);

  bool increaseCode(uint16_t delta);
  bool decreaseCode(uint16_t delta);
  bool increaseVoltage(float volts);
  bool decreaseVoltage(float volts);
  bool increasePercent(float percent);
  bool decreasePercent(float percent);

  // Adjusts selected decimal digit with carry/borrow.
  bool adjustByDigit(uint8_t digitIndexFromRight, int8_t steps);

 private:
  static float clampFloat(float value, float minValue, float maxValue);
  static uint16_t pow10(uint8_t exponent);
  static uint8_t countDigits(uint16_t value);

  Config config_;
  DacDeviceInfo info_{};
  uint16_t maxCode_{0};
  uint8_t digitsCount_{1};
  uint16_t cachedCode_{0};
};

}  // namespace dac
