#include "adc/RP2040AdcDriver.h"

#include <hardware/adc.h>

namespace adc {

RP2040AdcDriver::RP2040AdcDriver() : config_() {}

RP2040AdcDriver::RP2040AdcDriver(const Config &config) : config_(config) {}

bool RP2040AdcDriver::begin() {
  adc_init();
  adc_gpio_init(26);
  adc_gpio_init(27);
  adc_gpio_init(28);
  adc_gpio_init(29);
  adc_set_temp_sensor_enabled(config_.enableTemperatureSensorChannel);
  return true;
}

uint8_t RP2040AdcDriver::channelCount() const {
  return config_.enableTemperatureSensorChannel ? (kExternalChannelCount + 1) : kExternalChannelCount;
}

int16_t RP2040AdcDriver::maxCode() const { return kMaxCode; }

float RP2040AdcDriver::fullScaleVoltage() const { return config_.referenceVoltage; }

AdcSample RP2040AdcDriver::readSingleEnded(uint8_t channel) {
  if (channel >= channelCount()) {
    return {};
  }

  if (channel == kTemperatureChannel && !config_.enableTemperatureSensorChannel) {
    return {};
  }

  adc_select_input(channel);
  delayMicroseconds(2);
  const uint16_t raw = adc_read();
  const float voltage = (static_cast<float>(raw) / static_cast<float>(kMaxCode)) * config_.referenceVoltage;

  return AdcSample{
      .ok = true,
      .rawCode = static_cast<int16_t>(raw),
      .inputVoltage = voltage,
  };
}

AdcSample RP2040AdcDriver::readDifferential(uint8_t positiveChannel, uint8_t negativeChannel) {
  (void)positiveChannel;
  (void)negativeChannel;
  return {};
}

}  // namespace adc
