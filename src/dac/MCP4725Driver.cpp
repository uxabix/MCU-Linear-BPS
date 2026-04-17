#include "dac/MCP4725Driver.h"

namespace dac {

namespace {
constexpr uint16_t kMcp4725MaxCode = 0x0FFF;
constexpr uint8_t kMcp4725ResolutionBits = 12;
}  // namespace

MCP4725Driver::MCP4725Driver(const Config &config, TwoWire &wire)
    : config_(config), wire_(wire) {}

bool MCP4725Driver::begin() {
  wire_.beginTransmission(config_.i2cAddress);
  return wire_.endTransmission() == 0;
}

bool MCP4725Driver::writeCode(uint16_t code) {
  const uint16_t clampedCode = code > kMcp4725MaxCode ? kMcp4725MaxCode : code;
  const uint8_t highByte = static_cast<uint8_t>((clampedCode >> 8) & 0x0F);
  const uint8_t lowByte = static_cast<uint8_t>(clampedCode & 0xFF);

  wire_.beginTransmission(config_.i2cAddress);
  wire_.write(highByte);
  wire_.write(lowByte);
  return wire_.endTransmission() == 0;
}

DacDeviceInfo MCP4725Driver::info() const {
  return DacDeviceInfo{
      .resolutionBits = kMcp4725ResolutionBits,
      .referenceVoltage = config_.referenceVoltage,
  };
}

}  // namespace dac
