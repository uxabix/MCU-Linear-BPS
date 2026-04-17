#pragma once

#include <Arduino.h>

namespace display {

class IDisplayDriver {
 public:
  virtual ~IDisplayDriver() = default;

  virtual bool begin() = 0;

  virtual uint16_t width() const = 0;
  virtual uint16_t height() const = 0;

  virtual void setAddressWindow(uint16_t x, uint16_t y, uint16_t w,
                                uint16_t h) = 0;
  virtual void writeColor(uint16_t color, uint32_t count) = 0;
  virtual void writePixels(const uint16_t *colors, uint32_t count) = 0;
};

}  // namespace display
