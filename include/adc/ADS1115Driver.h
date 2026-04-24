#pragma once

#include <Arduino.h>
#include <Wire.h>

#include "adc/IAdcDeviceDriver.h"

namespace adc {

enum class Ads1115Gain : uint8_t {
  Fs6144 = 0,
  Fs4096 = 1,
  Fs2048 = 2,
  Fs1024 = 3,
  Fs0512 = 4,
  Fs0256 = 5,
};

enum class Ads1115DataRate : uint8_t {
  Sps8 = 0,
  Sps16 = 1,
  Sps32 = 2,
  Sps64 = 3,
  Sps128 = 4,
  Sps250 = 5,
  Sps475 = 6,
  Sps860 = 7,
};

class ADS1115Driver : public IAdcDeviceDriver {
 public:
  struct Config {
    uint8_t i2cAddress{0x48};
    Ads1115Gain gain{Ads1115Gain::Fs4096};
    Ads1115DataRate dataRate{Ads1115DataRate::Sps128};
  };

  explicit ADS1115Driver(const Config &config, TwoWire &wire = Wire);

  bool begin() override;
  uint8_t channelCount() const override;
  int16_t maxCode() const override;
  float fullScaleVoltage() const override;

  AdcSample readSingleEnded(uint8_t channel) override;
  AdcSample readDifferential(uint8_t positiveChannel, uint8_t negativeChannel) override;

 private:
  AdcSample readByMuxBits(uint16_t muxBits);
  bool writeConfigAndStart(uint16_t muxBits);
  bool waitForConversionComplete(uint32_t timeoutMs);
  bool readRegister16(uint8_t reg, uint16_t &outValue);
  bool readConversion(int16_t &outCode);
  static uint16_t dataRateToSamplesPerSecond(Ads1115DataRate rate);
  static float gainToFullScaleVoltage(Ads1115Gain gain);

  Config config_;
  TwoWire &wire_;
};

}  // namespace adc
