#pragma once

#include <Arduino.h>

namespace display {
namespace config {

struct DisplaySettings {
  uint16_t width;
  uint16_t height;

  // SPI bus pins used by the display.
  uint8_t pinSck;
  uint8_t pinMosi;
  uint8_t pinMiso;

  // ST7789 control pins.
  uint8_t pinCs;
  uint8_t pinDc;
  uint8_t pinRst;
  uint8_t pinBl;

  uint32_t spiFrequencyHz;
  // Screen orientation: 0=portrait, 1=landscape, 2=portrait flipped, 3=landscape flipped.
  uint8_t rotation;
  // If true, mirrors image top/bottom only in landscape modes (rotation 1 or 3).
  bool flipLandscapeVertical;
  uint16_t xOffset;
  uint16_t yOffset;
  // true enables color inversion command (useful for panels with inverted default colors).
  bool invertColors;
};

// Main hardware configuration point. Adjust these values for your board wiring.
// RP2040 Arduino mbed default SPI pins are:
//   SCK=GP18, MOSI=GP19, MISO=GP16, SS=GP17.
// Important: avoid using GP16 for DC when using default SPI, because it conflicts
// with hardware MISO pin configuration.
constexpr DisplaySettings kDisplaySettings{
    .width = 240,
    .height = 320,
    .pinSck = 18,
    .pinMosi = 19,
    .pinMiso = 16,
    .pinCs = 17,
    .pinDc = 15,
    .pinRst = 20,
    .pinBl = 21,
    .spiFrequencyHz = 40'000'000,
    .rotation = 1,
    .flipLandscapeVertical = true,
    .xOffset = 0,
    .yOffset = 0,
    .invertColors = true,
};

}  // namespace config
}  // namespace display
