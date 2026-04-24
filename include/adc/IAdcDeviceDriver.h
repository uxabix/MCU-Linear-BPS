#pragma once

#include <Arduino.h>

namespace adc {

enum class AdcMeasurementMode : uint8_t {
  SingleEnded = 0,
  Differential = 1,
};

struct AdcSample {
  bool ok{false};
  int16_t rawCode{0};
  float inputVoltage{0.0F};
};

class IAdcDeviceDriver {
 public:
  virtual ~IAdcDeviceDriver() = default;

  virtual bool begin() = 0;
  virtual uint8_t channelCount() const = 0;
  virtual int16_t maxCode() const = 0;
  virtual float fullScaleVoltage() const = 0;

  virtual AdcSample readSingleEnded(uint8_t channel) = 0;
  virtual AdcSample readDifferential(uint8_t positiveChannel, uint8_t negativeChannel) = 0;
};

}  // namespace adc
