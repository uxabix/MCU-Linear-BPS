#include "display/DisplayFacade.h"
#include "display/DisplayPerfConfig.h"

namespace {
// 5x7 font for ASCII characters 0x20..0x7E.
constexpr uint8_t kFont5x7[95][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x5F, 0x00, 0x00},
    {0x00, 0x07, 0x00, 0x07, 0x00}, {0x14, 0x7F, 0x14, 0x7F, 0x14},
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, {0x23, 0x13, 0x08, 0x64, 0x62},
    {0x36, 0x49, 0x55, 0x22, 0x50}, {0x00, 0x05, 0x03, 0x00, 0x00},
    {0x00, 0x1C, 0x22, 0x41, 0x00}, {0x00, 0x41, 0x22, 0x1C, 0x00},
    {0x14, 0x08, 0x3E, 0x08, 0x14}, {0x08, 0x08, 0x3E, 0x08, 0x08},
    {0x00, 0x50, 0x30, 0x00, 0x00}, {0x08, 0x08, 0x08, 0x08, 0x08},
    {0x00, 0x60, 0x60, 0x00, 0x00}, {0x20, 0x10, 0x08, 0x04, 0x02},
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, {0x00, 0x42, 0x7F, 0x40, 0x00},
    {0x42, 0x61, 0x51, 0x49, 0x46}, {0x21, 0x41, 0x45, 0x4B, 0x31},
    {0x18, 0x14, 0x12, 0x7F, 0x10}, {0x27, 0x45, 0x45, 0x45, 0x39},
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, {0x01, 0x71, 0x09, 0x05, 0x03},
    {0x36, 0x49, 0x49, 0x49, 0x36}, {0x06, 0x49, 0x49, 0x29, 0x1E},
    {0x00, 0x36, 0x36, 0x00, 0x00}, {0x00, 0x56, 0x36, 0x00, 0x00},
    {0x08, 0x14, 0x22, 0x41, 0x00}, {0x14, 0x14, 0x14, 0x14, 0x14},
    {0x00, 0x41, 0x22, 0x14, 0x08}, {0x02, 0x01, 0x51, 0x09, 0x06},
    {0x32, 0x49, 0x79, 0x41, 0x3E}, {0x7E, 0x11, 0x11, 0x11, 0x7E},
    {0x7F, 0x49, 0x49, 0x49, 0x36}, {0x3E, 0x41, 0x41, 0x41, 0x22},
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, {0x7F, 0x49, 0x49, 0x49, 0x41},
    {0x7F, 0x09, 0x09, 0x09, 0x01}, {0x3E, 0x41, 0x49, 0x49, 0x7A},
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, {0x00, 0x41, 0x7F, 0x41, 0x00},
    {0x20, 0x40, 0x41, 0x3F, 0x01}, {0x7F, 0x08, 0x14, 0x22, 0x41},
    {0x7F, 0x40, 0x40, 0x40, 0x40}, {0x7F, 0x02, 0x0C, 0x02, 0x7F},
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, {0x3E, 0x41, 0x41, 0x41, 0x3E},
    {0x7F, 0x09, 0x09, 0x09, 0x06}, {0x3E, 0x41, 0x51, 0x21, 0x5E},
    {0x7F, 0x09, 0x19, 0x29, 0x46}, {0x46, 0x49, 0x49, 0x49, 0x31},
    {0x01, 0x01, 0x7F, 0x01, 0x01}, {0x3F, 0x40, 0x40, 0x40, 0x3F},
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, {0x3F, 0x40, 0x38, 0x40, 0x3F},
    {0x63, 0x14, 0x08, 0x14, 0x63}, {0x07, 0x08, 0x70, 0x08, 0x07},
    {0x61, 0x51, 0x49, 0x45, 0x43}, {0x00, 0x7F, 0x41, 0x41, 0x00},
    {0x02, 0x04, 0x08, 0x10, 0x20}, {0x00, 0x41, 0x41, 0x7F, 0x00},
    {0x04, 0x02, 0x01, 0x02, 0x04}, {0x40, 0x40, 0x40, 0x40, 0x40},
    {0x00, 0x01, 0x02, 0x04, 0x00}, {0x20, 0x54, 0x54, 0x54, 0x78},
    {0x7F, 0x48, 0x44, 0x44, 0x38}, {0x38, 0x44, 0x44, 0x44, 0x20},
    {0x38, 0x44, 0x44, 0x48, 0x7F}, {0x38, 0x54, 0x54, 0x54, 0x18},
    {0x08, 0x7E, 0x09, 0x01, 0x02}, {0x08, 0x14, 0x54, 0x54, 0x3C},
    {0x7F, 0x08, 0x04, 0x04, 0x78}, {0x00, 0x44, 0x7D, 0x40, 0x00},
    {0x20, 0x40, 0x44, 0x3D, 0x00}, {0x7F, 0x10, 0x28, 0x44, 0x00},
    {0x00, 0x41, 0x7F, 0x40, 0x00}, {0x7C, 0x04, 0x18, 0x04, 0x78},
    {0x7C, 0x08, 0x04, 0x04, 0x78}, {0x38, 0x44, 0x44, 0x44, 0x38},
    {0x7C, 0x14, 0x14, 0x14, 0x08}, {0x08, 0x14, 0x14, 0x18, 0x7C},
    {0x7C, 0x08, 0x04, 0x04, 0x08}, {0x48, 0x54, 0x54, 0x54, 0x20},
    {0x04, 0x3F, 0x44, 0x40, 0x20}, {0x3C, 0x40, 0x40, 0x20, 0x7C},
    {0x1C, 0x20, 0x40, 0x20, 0x1C}, {0x3C, 0x40, 0x30, 0x40, 0x3C},
    {0x44, 0x28, 0x10, 0x28, 0x44}, {0x0C, 0x50, 0x50, 0x50, 0x3C},
    {0x44, 0x64, 0x54, 0x4C, 0x44}, {0x00, 0x08, 0x36, 0x41, 0x00},
    {0x00, 0x00, 0x7F, 0x00, 0x00}, {0x00, 0x41, 0x36, 0x08, 0x00},
    {0x10, 0x08, 0x08, 0x10, 0x08},
};
}  // namespace

namespace display {

DisplayFacade::DisplayFacade(IDisplayDriver &driver) : driver_(driver) {}

bool DisplayFacade::begin() { return driver_.begin(); }

uint16_t DisplayFacade::width() const { return driver_.width(); }

uint16_t DisplayFacade::height() const { return driver_.height(); }

uint16_t DisplayFacade::color565(uint8_t r, uint8_t g, uint8_t b) {
  return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) |
                               (b >> 3));
}

void DisplayFacade::clear(uint16_t color) {
  driver_.setAddressWindow(0, 0, driver_.width(), driver_.height());
  driver_.writeColor(color, static_cast<uint32_t>(driver_.width()) *
                                static_cast<uint32_t>(driver_.height()));
}

void DisplayFacade::drawPixel(int16_t x, int16_t y, uint16_t color) {
  if (!inBounds(x, y)) {
    return;
  }

  driver_.setAddressWindow(static_cast<uint16_t>(x), static_cast<uint16_t>(y),
                           1, 1);
  driver_.writeColor(color, 1);
}

void DisplayFacade::drawFastHLine(int16_t x, int16_t y, int16_t w,
                                  uint16_t color) {
  if (w <= 0 || y < 0 || y >= static_cast<int16_t>(driver_.height())) {
    return;
  }

  int16_t x0 = x;
  int16_t width = w;
  if (x0 < 0) {
    width += x0;
    x0 = 0;
  }
  const int16_t maxWidth = static_cast<int16_t>(driver_.width());
  if (x0 + width > maxWidth) {
    width = maxWidth - x0;
  }
  if (width <= 0) {
    return;
  }

  driver_.setAddressWindow(static_cast<uint16_t>(x0), static_cast<uint16_t>(y),
                           static_cast<uint16_t>(width), 1);
  driver_.writeColor(color, static_cast<uint32_t>(width));
}

void DisplayFacade::drawFastVLine(int16_t x, int16_t y, int16_t h,
                                  uint16_t color) {
  if (h <= 0 || x < 0 || x >= static_cast<int16_t>(driver_.width())) {
    return;
  }

  int16_t y0 = y;
  int16_t heightPx = h;
  if (y0 < 0) {
    heightPx += y0;
    y0 = 0;
  }
  const int16_t maxHeight = static_cast<int16_t>(driver_.height());
  if (y0 + heightPx > maxHeight) {
    heightPx = maxHeight - y0;
  }
  if (heightPx <= 0) {
    return;
  }

  driver_.setAddressWindow(static_cast<uint16_t>(x), static_cast<uint16_t>(y0),
                           1, static_cast<uint16_t>(heightPx));
  driver_.writeColor(color, static_cast<uint32_t>(heightPx));
}

void DisplayFacade::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                             uint16_t color) {
  int16_t dx = abs(x1 - x0);
  int16_t sx = (x0 < x1) ? 1 : -1;
  int16_t dy = -abs(y1 - y0);
  int16_t sy = (y0 < y1) ? 1 : -1;
  int16_t error = dx + dy;

  while (true) {
    drawPixel(x0, y0, color);
    if (x0 == x1 && y0 == y1) {
      break;
    }
    const int16_t e2 = static_cast<int16_t>(2 * error);
    if (e2 >= dy) {
      error += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      error += dx;
      y0 += sy;
    }
  }
}

void DisplayFacade::drawRect(int16_t x, int16_t y, int16_t w, int16_t h,
                             uint16_t color) {
  if (w <= 0 || h <= 0) {
    return;
  }

  drawFastHLine(x, y, w, color);
  drawFastHLine(x, static_cast<int16_t>(y + h - 1), w, color);
  drawFastVLine(x, y, h, color);
  drawFastVLine(static_cast<int16_t>(x + w - 1), y, h, color);
}

void DisplayFacade::fillRect(int16_t x, int16_t y, int16_t w, int16_t h,
                             uint16_t color) {
  if (w <= 0 || h <= 0) {
    return;
  }

  int16_t x0 = x;
  int16_t y0 = y;
  int16_t widthPx = w;
  int16_t heightPx = h;

  if (x0 < 0) {
    widthPx += x0;
    x0 = 0;
  }
  if (y0 < 0) {
    heightPx += y0;
    y0 = 0;
  }

  const int16_t maxWidth = static_cast<int16_t>(driver_.width());
  const int16_t maxHeight = static_cast<int16_t>(driver_.height());
  if (x0 + widthPx > maxWidth) {
    widthPx = maxWidth - x0;
  }
  if (y0 + heightPx > maxHeight) {
    heightPx = maxHeight - y0;
  }
  if (widthPx <= 0 || heightPx <= 0) {
    return;
  }

  driver_.setAddressWindow(static_cast<uint16_t>(x0), static_cast<uint16_t>(y0),
                           static_cast<uint16_t>(widthPx),
                           static_cast<uint16_t>(heightPx));
  driver_.writeColor(color, static_cast<uint32_t>(widthPx) *
                                static_cast<uint32_t>(heightPx));
}

void DisplayFacade::drawCircle(int16_t x0, int16_t y0, int16_t r,
                               uint16_t color) {
  if (r < 0) {
    return;
  }

  int16_t f = static_cast<int16_t>(1 - r);
  int16_t ddF_x = 1;
  int16_t ddF_y = static_cast<int16_t>(-2 * r);
  int16_t x = 0;
  int16_t y = r;

  drawPixel(x0, static_cast<int16_t>(y0 + r), color);
  drawPixel(x0, static_cast<int16_t>(y0 - r), color);
  drawPixel(static_cast<int16_t>(x0 + r), y0, color);
  drawPixel(static_cast<int16_t>(x0 - r), y0, color);

  while (x < y) {
    if (f >= 0) {
      y--;
      ddF_y = static_cast<int16_t>(ddF_y + 2);
      f = static_cast<int16_t>(f + ddF_y);
    }
    x++;
    ddF_x = static_cast<int16_t>(ddF_x + 2);
    f = static_cast<int16_t>(f + ddF_x);

    drawPixel(static_cast<int16_t>(x0 + x), static_cast<int16_t>(y0 + y),
              color);
    drawPixel(static_cast<int16_t>(x0 - x), static_cast<int16_t>(y0 + y),
              color);
    drawPixel(static_cast<int16_t>(x0 + x), static_cast<int16_t>(y0 - y),
              color);
    drawPixel(static_cast<int16_t>(x0 - x), static_cast<int16_t>(y0 - y),
              color);
    drawPixel(static_cast<int16_t>(x0 + y), static_cast<int16_t>(y0 + x),
              color);
    drawPixel(static_cast<int16_t>(x0 - y), static_cast<int16_t>(y0 + x),
              color);
    drawPixel(static_cast<int16_t>(x0 + y), static_cast<int16_t>(y0 - x),
              color);
    drawPixel(static_cast<int16_t>(x0 - y), static_cast<int16_t>(y0 - x),
              color);
  }
}

void DisplayFacade::fillCircle(int16_t x0, int16_t y0, int16_t r,
                               uint16_t color) {
  if (r < 0) {
    return;
  }

  drawFastVLine(x0, static_cast<int16_t>(y0 - r), static_cast<int16_t>(2 * r + 1),
                color);

  int16_t f = static_cast<int16_t>(1 - r);
  int16_t ddF_x = 1;
  int16_t ddF_y = static_cast<int16_t>(-2 * r);
  int16_t x = 0;
  int16_t y = r;

  while (x < y) {
    if (f >= 0) {
      y--;
      ddF_y = static_cast<int16_t>(ddF_y + 2);
      f = static_cast<int16_t>(f + ddF_y);
    }
    x++;
    ddF_x = static_cast<int16_t>(ddF_x + 2);
    f = static_cast<int16_t>(f + ddF_x);

    drawFastVLine(static_cast<int16_t>(x0 + x), static_cast<int16_t>(y0 - y),
                  static_cast<int16_t>(2 * y + 1), color);
    drawFastVLine(static_cast<int16_t>(x0 - x), static_cast<int16_t>(y0 - y),
                  static_cast<int16_t>(2 * y + 1), color);
    drawFastVLine(static_cast<int16_t>(x0 + y), static_cast<int16_t>(y0 - x),
                  static_cast<int16_t>(2 * x + 1), color);
    drawFastVLine(static_cast<int16_t>(x0 - y), static_cast<int16_t>(y0 - x),
                  static_cast<int16_t>(2 * x + 1), color);
  }
}

void DisplayFacade::drawChar(int16_t x, int16_t y, char c, uint16_t color,
                             uint16_t bg, uint8_t size) {
  if (size == 0) {
    return;
  }

#if DISPLAY_FACADE_ENABLE_FAST_TEXT
  if (size == 1 && x >= 0 && y >= 0 &&
      x + 5 < static_cast<int16_t>(driver_.width()) &&
      y + 6 < static_cast<int16_t>(driver_.height())) {
    const uint8_t *glyph = fontForChar(c);
    constexpr uint16_t kFastCharWidth = 6;
    constexpr uint16_t kFastCharHeight = 7;
    uint16_t pixels[kFastCharWidth * kFastCharHeight];

    for (uint8_t row = 0; row < kFastCharHeight; ++row) {
      for (uint8_t col = 0; col < kFastCharWidth; ++col) {
        uint16_t pixelColor = bg;
        if (col < 5) {
          const bool isSet = ((glyph[col] >> row) & 0x01U) != 0;
          pixelColor = isSet ? color : bg;
        }
        pixels[row * kFastCharWidth + col] = pixelColor;
      }
    }

    driver_.setAddressWindow(static_cast<uint16_t>(x), static_cast<uint16_t>(y),
                             kFastCharWidth, kFastCharHeight);
    driver_.writePixels(pixels, kFastCharWidth * kFastCharHeight);
    return;
  }
#endif

  const uint8_t *glyph = fontForChar(c);
  for (uint8_t col = 0; col < 5; ++col) {
    const uint8_t line = glyph[col];
    for (uint8_t row = 0; row < 7; ++row) {
      const bool isSet = (line >> row) & 0x01;
      const int16_t px = static_cast<int16_t>(x + col * size);
      const int16_t py = static_cast<int16_t>(y + row * size);
      if (isSet) {
        if (size == 1) {
          drawPixel(px, py, color);
        } else {
          fillRect(px, py, size, size, color);
        }
      } else if (bg != color) {
        if (size == 1) {
          drawPixel(px, py, bg);
        } else {
          fillRect(px, py, size, size, bg);
        }
      }
    }
  }

  if (bg != color) {
    const int16_t gapX = static_cast<int16_t>(x + 5 * size);
    if (size == 1) {
      drawFastVLine(gapX, y, 7, bg);
    } else {
      fillRect(gapX, y, size, static_cast<int16_t>(7 * size), bg);
    }
  }
}

void DisplayFacade::drawText(int16_t x, int16_t y, const char *text,
                             uint16_t color, uint16_t bg, uint8_t size) {
  if (text == nullptr || size == 0) {
    return;
  }

  int16_t cursorX = x;
  int16_t cursorY = y;

  for (size_t i = 0; text[i] != '\0'; ++i) {
    const char c = text[i];
    if (c == '\n') {
      cursorX = x;
      cursorY = static_cast<int16_t>(cursorY + size * 8);
      continue;
    }
    drawChar(cursorX, cursorY, c, color, bg, size);
    cursorX = static_cast<int16_t>(cursorX + size * 6);
  }
}

void DisplayFacade::drawMenu(const char *const *items, size_t count,
                             size_t selectedIndex, const MenuStyle &style) {
  if (items == nullptr || count == 0) {
    return;
  }

  clear(style.backgroundColor);

  for (size_t i = 0; i < count; ++i) {
    const bool isSelected = (i == selectedIndex);
    const uint16_t rowY = static_cast<uint16_t>(style.topPadding +
                                                i * style.itemHeight);
    const uint16_t rowBg =
        isSelected ? style.selectedBackgroundColor : style.backgroundColor;
    const uint16_t rowFg = isSelected ? style.selectedTextColor : style.textColor;

    fillRect(0, static_cast<int16_t>(rowY), static_cast<int16_t>(width()),
             static_cast<int16_t>(style.itemHeight), rowBg);
    drawText(8, static_cast<int16_t>(rowY + 4), items[i], rowFg, rowBg,
             style.textSize);
  }
}

bool DisplayFacade::inBounds(int16_t x, int16_t y) const {
  return x >= 0 && x < static_cast<int16_t>(driver_.width()) && y >= 0 &&
         y < static_cast<int16_t>(driver_.height());
}

const uint8_t *DisplayFacade::fontForChar(char c) {
  if (c < 32 || c > 126) {
    c = '?';
  }
  return kFont5x7[static_cast<uint8_t>(c - 32)];
}

}  // namespace display
