#pragma once

#include <Arduino.h>

#include "display/IDisplayDriver.h"

namespace display {

class DisplayFacade {
 public:
  struct MenuStyle {
    uint16_t backgroundColor;
    uint16_t selectedBackgroundColor;
    uint16_t textColor;
    uint16_t selectedTextColor;
    uint8_t textSize;
    uint16_t itemHeight;
    uint16_t topPadding;
  };

  explicit DisplayFacade(IDisplayDriver &driver);

  bool begin();
  uint16_t width() const;
  uint16_t height() const;

  static uint16_t color565(uint8_t r, uint8_t g, uint8_t b);

  void clear(uint16_t color);
  void drawPixel(int16_t x, int16_t y, uint16_t color);
  void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color);
  void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color);
  void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
  void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
  void drawCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color);
  void fillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color);

  void drawChar(int16_t x, int16_t y, char c, uint16_t color, uint16_t bg,
                uint8_t size = 1);
  void drawText(int16_t x, int16_t y, const char *text, uint16_t color,
                uint16_t bg, uint8_t size = 1);

  void drawMenu(const char *const *items, size_t count, size_t selectedIndex,
                const MenuStyle &style);

 private:
  bool inBounds(int16_t x, int16_t y) const;
  static const uint8_t *fontForChar(char c);

  IDisplayDriver &driver_;
};

struct Colors {
  static constexpr uint16_t Black = 0x0000;
  static constexpr uint16_t White = 0xFFFF;
  static constexpr uint16_t Red = 0xF800;
  static constexpr uint16_t Green = 0x07E0;
  static constexpr uint16_t Blue = 0x001F;
  static constexpr uint16_t Cyan = 0x07FF;
  static constexpr uint16_t Magenta = 0xF81F;
  static constexpr uint16_t Yellow = 0xFFE0;
  static constexpr uint16_t Gray = 0x8410;
};

}  // namespace display
