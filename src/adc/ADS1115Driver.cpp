#include "adc/ADS1115Driver.h"

#include <mbed.h>

namespace adc {

namespace {
constexpr uint8_t kRegConversion = 0x00;
constexpr uint8_t kRegConfig = 0x01;
constexpr uint8_t kChannelCount = 4;
constexpr int16_t kMaxCode = 32767;
constexpr uint16_t kConfigOsSingleShot = (1U << 15);
constexpr uint16_t kConfigModeSingleShot = (1U << 8);
constexpr uint16_t kConfigComparatorDisable = 0x0003;
}  // namespace

ADS1115Driver::ADS1115Driver(const Config &config, TwoWire &wire) : config_(config), wire_(wire) {}

bool ADS1115Driver::begin() {
  wire_.beginTransmission(config_.i2cAddress);
  return wire_.endTransmission() == 0;
}

uint8_t ADS1115Driver::channelCount() const { return kChannelCount; }

int16_t ADS1115Driver::maxCode() const { return kMaxCode; }

float ADS1115Driver::fullScaleVoltage() const { return gainToFullScaleVoltage(config_.gain); }

AdcSample ADS1115Driver::readSingleEnded(uint8_t channel) {
  if (channel >= kChannelCount) {
    return {};
  }

  const uint16_t muxBits = static_cast<uint16_t>(0x4U + channel);
  return readByMuxBits(muxBits);
}

AdcSample ADS1115Driver::readDifferential(uint8_t positiveChannel, uint8_t negativeChannel) {
  uint16_t muxBits = 0xFFFF;
  if (positiveChannel == 0 && negativeChannel == 1) {
    muxBits = 0x0;
  } else if (positiveChannel == 0 && negativeChannel == 3) {
    muxBits = 0x1;
  } else if (positiveChannel == 1 && negativeChannel == 3) {
    muxBits = 0x2;
  } else if (positiveChannel == 2 && negativeChannel == 3) {
    muxBits = 0x3;
  }

  if (muxBits == 0xFFFF) {
    return {};
  }

  return readByMuxBits(muxBits);
}

AdcSample ADS1115Driver::readByMuxBits(uint16_t muxBits) {
  if (!writeConfigAndStart(muxBits)) {
    return {};
  }

  const uint16_t sps = dataRateToSamplesPerSecond(config_.dataRate);
  const uint32_t conversionTimeMs = (1000UL + static_cast<uint32_t>(sps) - 1UL) / sps;
  const uint32_t timeoutMs = conversionTimeMs + 4UL;
  if (!waitForConversionComplete(timeoutMs)) {
    return {};
  }

  int16_t raw = 0;
  if (!readConversion(raw)) {
    return {};
  }

  const float voltage = (static_cast<float>(raw) / static_cast<float>(kMaxCode)) *
                        gainToFullScaleVoltage(config_.gain);
  return AdcSample{
      .ok = true,
      .rawCode = raw,
      .inputVoltage = voltage,
  };
}

bool ADS1115Driver::writeConfigAndStart(uint16_t muxBits) {
  const uint16_t gainBits = static_cast<uint16_t>(config_.gain) & 0x7U;
  const uint16_t drBits = static_cast<uint16_t>(config_.dataRate) & 0x7U;

  const uint16_t configWord = kConfigOsSingleShot | (muxBits << 12) | (gainBits << 9) |
                              kConfigModeSingleShot | (drBits << 5) | kConfigComparatorDisable;

  wire_.beginTransmission(config_.i2cAddress);
  wire_.write(kRegConfig);
  wire_.write(static_cast<uint8_t>((configWord >> 8) & 0xFF));
  wire_.write(static_cast<uint8_t>(configWord & 0xFF));
  return wire_.endTransmission() == 0;
}

bool ADS1115Driver::waitForConversionComplete(uint32_t timeoutMs) {
  const uint32_t startedAt = millis();
  while (millis() - startedAt <= timeoutMs) {
    uint16_t configReg = 0;
    if (!readRegister16(kRegConfig, configReg)) {
      return false;
    }

    if ((configReg & kConfigOsSingleShot) != 0) {
      return true;
    }
    rtos::ThisThread::sleep_for(std::chrono::milliseconds(1));
  }
  return false;
}

bool ADS1115Driver::readRegister16(uint8_t reg, uint16_t &outValue) {
  wire_.beginTransmission(config_.i2cAddress);
  wire_.write(reg);
  if (wire_.endTransmission(false) != 0) {
    return false;
  }

  if (wire_.requestFrom(static_cast<int>(config_.i2cAddress), 2) != 2) {
    return false;
  }

  const uint8_t high = wire_.read();
  const uint8_t low = wire_.read();
  outValue = static_cast<uint16_t>((static_cast<uint16_t>(high) << 8) | low);
  return true;
}

bool ADS1115Driver::readConversion(int16_t &outCode) {
  uint16_t raw = 0;
  if (!readRegister16(kRegConversion, raw)) {
    return false;
  }
  outCode = static_cast<int16_t>(raw);
  return true;
}

uint16_t ADS1115Driver::dataRateToSamplesPerSecond(Ads1115DataRate rate) {
  switch (rate) {
    case Ads1115DataRate::Sps8:
      return 8;
    case Ads1115DataRate::Sps16:
      return 16;
    case Ads1115DataRate::Sps32:
      return 32;
    case Ads1115DataRate::Sps64:
      return 64;
    case Ads1115DataRate::Sps128:
      return 128;
    case Ads1115DataRate::Sps250:
      return 250;
    case Ads1115DataRate::Sps475:
      return 475;
    case Ads1115DataRate::Sps860:
      return 860;
    default:
      return 128;
  }
}

float ADS1115Driver::gainToFullScaleVoltage(Ads1115Gain gain) {
  switch (gain) {
    case Ads1115Gain::Fs6144:
      return 6.144F;
    case Ads1115Gain::Fs4096:
      return 4.096F;
    case Ads1115Gain::Fs2048:
      return 2.048F;
    case Ads1115Gain::Fs1024:
      return 1.024F;
    case Ads1115Gain::Fs0512:
      return 0.512F;
    case Ads1115Gain::Fs0256:
      return 0.256F;
    default:
      return 4.096F;
  }
}

}  // namespace adc
