#pragma once

#include <Arduino.h>
#include <Wire.h>

#include "display/DisplayFacade.h"

namespace diagnostics {

struct I2cScanResult {
  static constexpr size_t kMaxFoundAddresses = 32;
  uint8_t addresses[kMaxFoundAddresses]{};
  size_t count{0};
  bool overflow{false};
};

class I2cScanner {
 public:
  explicit I2cScanner(TwoWire &wire = Wire);

  I2cScanResult scan(uint8_t firstAddress = 0x03, uint8_t lastAddress = 0x77) const;
  void printToSerial(const I2cScanResult &result) const;
  void drawToDisplay(display::DisplayFacade &display, const I2cScanResult &result) const;

 private:
  TwoWire &wire_;
};

}  // namespace diagnostics
