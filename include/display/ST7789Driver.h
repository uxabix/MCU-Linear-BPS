#pragma once

#include <Arduino.h>
#include <SPI.h>

#include "display/DisplayConfig.h"
#include "display/IDisplayDriver.h"

namespace display {

class ST7789Driver final : public IDisplayDriver {
 public:
  explicit ST7789Driver(SPIClass &spi = SPI);

  bool begin() override;
  uint16_t width() const override;
  uint16_t height() const override;

  void setAddressWindow(uint16_t x, uint16_t y, uint16_t w,
                        uint16_t h) override;
  void writeColor(uint16_t color, uint32_t count) override;
  void writePixels(const uint16_t *colors, uint32_t count) override;

 private:
  void hardwareReset() const;
  void selectChip() const;
  void deselectChip() const;
  void writeCommand(uint8_t command) const;
  void writeData(const uint8_t *data, size_t count) const;
  void setRotation(uint8_t rotation);

  SPIClass &spi_;
  config::DisplaySettings cfg_;
  uint16_t currentWidth_;
  uint16_t currentHeight_;
};

}  // namespace display
