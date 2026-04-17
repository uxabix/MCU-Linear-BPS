#pragma once

#include <Arduino.h>

namespace dac {

struct DacDeviceInfo {
  uint8_t resolutionBits;
  float referenceVoltage;
};

class IDacDeviceDriver {
 public:
  virtual ~IDacDeviceDriver() = default;

  virtual bool begin() = 0;
  virtual bool writeCode(uint16_t code) = 0;
  virtual DacDeviceInfo info() const = 0;
};

}  // namespace dac
