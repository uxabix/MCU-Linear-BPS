#pragma once

#include <Arduino.h>
#include <Wire.h>

#include "dac/IDacDeviceDriver.h"

namespace dac {

class MCP4725Driver final : public IDacDeviceDriver {
 public:
  struct Config {
    uint8_t i2cAddress;
    float referenceVoltage;
  };

  explicit MCP4725Driver(const Config &config, TwoWire &wire = Wire);

  bool begin() override;
  bool writeCode(uint16_t code) override;
  DacDeviceInfo info() const override;

 private:
  Config config_;
  TwoWire &wire_;
};

}  // namespace dac
