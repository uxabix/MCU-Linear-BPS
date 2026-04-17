#include "dac/DacChannel.h"

namespace dac {

DacChannel::DacChannel(const Config &config) : config_(config) {}

bool DacChannel::begin() {
  info_ = config_.driver.info();
  if (info_.resolutionBits == 0 || info_.resolutionBits > 15 ||
      info_.referenceVoltage <= 0.0F) {
    return false;
  }

  maxCode_ = static_cast<uint16_t>((1U << info_.resolutionBits) - 1U);
  digitsCount_ = countDigits(maxCode_);
  cachedCode_ = config_.startupCode > maxCode_ ? maxCode_ : config_.startupCode;

  if (!config_.driver.begin()) {
    return false;
  }
  return config_.driver.writeCode(cachedCode_);
}

const char *DacChannel::name() const { return config_.name; }

uint16_t DacChannel::code() const { return cachedCode_; }

float DacChannel::voltage() const {
  return (static_cast<float>(cachedCode_) / static_cast<float>(maxCode_)) *
         info_.referenceVoltage;
}

float DacChannel::percent() const {
  return (static_cast<float>(cachedCode_) / static_cast<float>(maxCode_)) *
         100.0F;
}

uint16_t DacChannel::maxCode() const { return maxCode_; }

uint8_t DacChannel::digitsCount() const { return digitsCount_; }

bool DacChannel::setCode(uint16_t code) {
  const uint16_t clamped = code > maxCode_ ? maxCode_ : code;
  if (!config_.driver.writeCode(clamped)) {
    return false;
  }
  cachedCode_ = clamped;
  return true;
}

bool DacChannel::setVoltage(float volts) {
  const float clamped = clampFloat(volts, 0.0F, info_.referenceVoltage);
  const float normalized = clamped / info_.referenceVoltage;
  const uint16_t target =
      static_cast<uint16_t>(normalized * static_cast<float>(maxCode_) + 0.5F);
  return setCode(target);
}

bool DacChannel::setPercent(float percent) {
  const float clamped = clampFloat(percent, 0.0F, 100.0F);
  const float normalized = clamped / 100.0F;
  const uint16_t target =
      static_cast<uint16_t>(normalized * static_cast<float>(maxCode_) + 0.5F);
  return setCode(target);
}

bool DacChannel::increaseCode(uint16_t delta) {
  const uint32_t sum = static_cast<uint32_t>(cachedCode_) + delta;
  return setCode(sum > maxCode_ ? maxCode_ : static_cast<uint16_t>(sum));
}

bool DacChannel::decreaseCode(uint16_t delta) {
  if (delta >= cachedCode_) {
    return setCode(0);
  }
  return setCode(static_cast<uint16_t>(cachedCode_ - delta));
}

bool DacChannel::increaseVoltage(float volts) { return setVoltage(voltage() + volts); }

bool DacChannel::decreaseVoltage(float volts) { return setVoltage(voltage() - volts); }

bool DacChannel::increasePercent(float percentDelta) {
  return setPercent(percent() + percentDelta);
}

bool DacChannel::decreasePercent(float percentDelta) {
  return setPercent(percent() - percentDelta);
}

bool DacChannel::adjustByDigit(uint8_t digitIndexFromRight, int8_t steps) {
  if (steps == 0) {
    return true;
  }

  const uint8_t boundedIndex =
      digitIndexFromRight >= digitsCount_ ? static_cast<uint8_t>(digitsCount_ - 1)
                                          : digitIndexFromRight;
  const uint16_t digitWeight = pow10(boundedIndex);
  int32_t workingValue = cachedCode_;

  const int16_t absSteps = steps > 0 ? steps : static_cast<int8_t>(-steps);
  for (int16_t i = 0; i < absSteps; ++i) {
    if (steps > 0) {
      workingValue += digitWeight;
      if (workingValue > static_cast<int32_t>(maxCode_)) {
        workingValue = maxCode_;
        break;
      }
    } else {
      workingValue -= digitWeight;
      if (workingValue < 0) {
        workingValue = 0;
        break;
      }
    }
  }

  return setCode(static_cast<uint16_t>(workingValue));
}

float DacChannel::clampFloat(float value, float minValue, float maxValue) {
  if (value < minValue) {
    return minValue;
  }
  if (value > maxValue) {
    return maxValue;
  }
  return value;
}

uint16_t DacChannel::pow10(uint8_t exponent) {
  uint16_t result = 1;
  for (uint8_t i = 0; i < exponent; ++i) {
    result = static_cast<uint16_t>(result * 10U);
  }
  return result;
}

uint8_t DacChannel::countDigits(uint16_t value) {
  uint8_t digits = 1;
  while (value >= 10) {
    value = static_cast<uint16_t>(value / 10U);
    ++digits;
  }
  return digits;
}

}  // namespace dac
