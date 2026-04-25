#pragma once

#include <Arduino.h>

#include "adc/IAdcDeviceDriver.h"

namespace adc {

class RP2040AdcDriver : public IAdcDeviceDriver {
 public:
  struct Config {
    float referenceVoltage{3.3F};
    bool enableTemperatureSensorChannel{false};
  };

  RP2040AdcDriver();
  explicit RP2040AdcDriver(const Config &config);

  bool begin() override;
  uint8_t channelCount() const override;
  int16_t maxCode() const override;
  float fullScaleVoltage() const override;

  AdcSample readSingleEnded(uint8_t channel) override;
  AdcSample readDifferential(uint8_t positiveChannel, uint8_t negativeChannel) override;

 private:
  static constexpr uint8_t kExternalChannelCount = 4;
  static constexpr uint8_t kTemperatureChannel = 4;
  static constexpr int16_t kMaxCode = 4095;

  Config config_;
};

}  // namespace adc
