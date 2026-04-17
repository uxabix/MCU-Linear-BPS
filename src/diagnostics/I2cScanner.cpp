#include "diagnostics/I2cScanner.h"

#include <cstdio>

namespace diagnostics {

I2cScanner::I2cScanner(TwoWire &wire) : wire_(wire) {}

I2cScanResult I2cScanner::scan(uint8_t firstAddress, uint8_t lastAddress) const {
  I2cScanResult result;
  if (firstAddress > lastAddress) {
    return result;
  }

  for (uint16_t address = firstAddress; address <= lastAddress; ++address) {
    wire_.beginTransmission(static_cast<uint8_t>(address));
    if (wire_.endTransmission() == 0) {
      if (result.count < I2cScanResult::kMaxFoundAddresses) {
        result.addresses[result.count++] = static_cast<uint8_t>(address);
      } else {
        result.overflow = true;
      }
    }
  }

  return result;
}

void I2cScanner::printToSerial(const I2cScanResult &result) const {
  Serial.println("I2C scan started...");
  if (result.count == 0) {
    Serial.println("I2C scan: no devices found.");
    return;
  }

  Serial.print("I2C scan: found ");
  Serial.print(result.count);
  Serial.println(" device(s):");
  for (size_t i = 0; i < result.count; ++i) {
    char line[24];
    std::snprintf(line, sizeof(line), " - 0x%02X", result.addresses[i]);
    Serial.println(line);
  }
  if (result.overflow) {
    Serial.println("I2C scan warning: result list overflow.");
  }
}

void I2cScanner::drawToDisplay(display::DisplayFacade &display, const I2cScanResult &result) const {
  display.clear(display::Colors::Black);
  display.drawText(8, 8, "I2C scan result", display::Colors::Yellow, display::Colors::Black, 1);

  if (result.count == 0) {
    display.drawText(8, 28, "No I2C devices found", display::Colors::White, display::Colors::Black, 1);
    return;
  }

  char title[48];
  std::snprintf(title, sizeof(title), "Found devices: %u", static_cast<unsigned>(result.count));
  display.drawText(8, 28, title, display::Colors::Green, display::Colors::Black, 1);

  for (size_t i = 0; i < result.count; ++i) {
    char row[24];
    std::snprintf(row, sizeof(row), "%u) 0x%02X", static_cast<unsigned>(i + 1U), result.addresses[i]);
    display.drawText(12, static_cast<int16_t>(44 + i * 14), row, display::Colors::White,
                     display::Colors::Black, 1);
  }

  if (result.overflow) {
    display.drawText(8, static_cast<int16_t>(44 + result.count * 14),
                     "Result overflow", display::Colors::Red, display::Colors::Black, 1);
  }
}

}  // namespace diagnostics
