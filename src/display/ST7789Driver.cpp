#include "display/ST7789Driver.h"

namespace {
constexpr uint8_t kCmdSwReset = 0x01;
constexpr uint8_t kCmdSlpOut = 0x11;
constexpr uint8_t kCmdNorOn = 0x13;
constexpr uint8_t kCmdInvOn = 0x21;
constexpr uint8_t kCmdDispOn = 0x29;
constexpr uint8_t kCmdCaseT = 0x2A;
constexpr uint8_t kCmdRaseT = 0x2B;
constexpr uint8_t kCmdRamWr = 0x2C;
constexpr uint8_t kCmdMadCtl = 0x36;
constexpr uint8_t kCmdColMod = 0x3A;

constexpr uint8_t kMadCtlRgb = 0x00;
constexpr uint8_t kMadCtlBgr = 0x08;
constexpr uint8_t kMadCtlMx = 0x40;
constexpr uint8_t kMadCtlMy = 0x80;
constexpr uint8_t kMadCtlMv = 0x20;
}  // namespace

namespace display {

ST7789Driver::ST7789Driver(SPIClass &spi)
    : spi_(spi),
      cfg_(config::kDisplaySettings),
      currentWidth_(cfg_.width),
      currentHeight_(cfg_.height) {}

bool ST7789Driver::begin() {
  if (cfg_.pinCs != 0xFF) {
    pinMode(cfg_.pinCs, OUTPUT);
    digitalWrite(cfg_.pinCs, HIGH);
  }
  pinMode(cfg_.pinDc, OUTPUT);
  if (cfg_.pinRst != 0xFF) {
    pinMode(cfg_.pinRst, OUTPUT);
  }
  digitalWrite(cfg_.pinDc, HIGH);

  if (cfg_.pinBl != 0xFF) {
    pinMode(cfg_.pinBl, OUTPUT);
    digitalWrite(cfg_.pinBl, HIGH);
  }

  spi_.begin();
  if (cfg_.pinRst != 0xFF) {
    hardwareReset();
  }

  writeCommand(kCmdSwReset);
  delay(150);

  writeCommand(kCmdSlpOut);
  delay(120);

  writeCommand(kCmdColMod);
  const uint8_t colorMode = 0x55;  // 16-bit 565.
  writeData(&colorMode, 1);
  delay(10);

  setRotation(cfg_.rotation);

  if (cfg_.invertColors) {
    writeCommand(kCmdInvOn);
  }

  writeCommand(kCmdNorOn);
  delay(10);

  writeCommand(kCmdDispOn);
  delay(120);

  return true;
}

uint16_t ST7789Driver::width() const { return currentWidth_; }

uint16_t ST7789Driver::height() const { return currentHeight_; }

void ST7789Driver::setAddressWindow(uint16_t x, uint16_t y, uint16_t w,
                                    uint16_t h) {
  const uint16_t xStart = x + cfg_.xOffset;
  const uint16_t yStart = y + cfg_.yOffset;
  const uint16_t xEnd = static_cast<uint16_t>(xStart + w - 1);
  const uint16_t yEnd = static_cast<uint16_t>(yStart + h - 1);

  uint8_t data[4];

  writeCommand(kCmdCaseT);
  data[0] = static_cast<uint8_t>(xStart >> 8);
  data[1] = static_cast<uint8_t>(xStart & 0xFF);
  data[2] = static_cast<uint8_t>(xEnd >> 8);
  data[3] = static_cast<uint8_t>(xEnd & 0xFF);
  writeData(data, 4);

  writeCommand(kCmdRaseT);
  data[0] = static_cast<uint8_t>(yStart >> 8);
  data[1] = static_cast<uint8_t>(yStart & 0xFF);
  data[2] = static_cast<uint8_t>(yEnd >> 8);
  data[3] = static_cast<uint8_t>(yEnd & 0xFF);
  writeData(data, 4);

  writeCommand(kCmdRamWr);
}

void ST7789Driver::writeColor(uint16_t color, uint32_t count) {
  spi_.beginTransaction(
      SPISettings(cfg_.spiFrequencyHz, MSBFIRST, SPI_MODE0));
  selectChip();
  digitalWrite(cfg_.pinDc, HIGH);

  while (count-- > 0) {
    spi_.transfer16(color);
  }

  deselectChip();
  spi_.endTransaction();
}

void ST7789Driver::writePixels(const uint16_t *colors, uint32_t count) {
  if (colors == nullptr) {
    return;
  }

  spi_.beginTransaction(
      SPISettings(cfg_.spiFrequencyHz, MSBFIRST, SPI_MODE0));
  selectChip();
  digitalWrite(cfg_.pinDc, HIGH);

  for (uint32_t i = 0; i < count; ++i) {
    spi_.transfer16(colors[i]);
  }

  deselectChip();
  spi_.endTransaction();
}

void ST7789Driver::hardwareReset() const {
  digitalWrite(cfg_.pinRst, HIGH);
  delay(10);
  digitalWrite(cfg_.pinRst, LOW);
  delay(10);
  digitalWrite(cfg_.pinRst, HIGH);
  delay(120);
}

void ST7789Driver::selectChip() const {
  if (cfg_.pinCs != 0xFF) {
    digitalWrite(cfg_.pinCs, LOW);
  }
}

void ST7789Driver::deselectChip() const {
  if (cfg_.pinCs != 0xFF) {
    digitalWrite(cfg_.pinCs, HIGH);
  }
}

void ST7789Driver::writeCommand(uint8_t command) const {
  spi_.beginTransaction(
      SPISettings(cfg_.spiFrequencyHz, MSBFIRST, SPI_MODE0));
  selectChip();
  digitalWrite(cfg_.pinDc, LOW);
  spi_.transfer(command);
  deselectChip();
  spi_.endTransaction();
}

void ST7789Driver::writeData(const uint8_t *data, size_t count) const {
  if (data == nullptr || count == 0) {
    return;
  }

  spi_.beginTransaction(
      SPISettings(cfg_.spiFrequencyHz, MSBFIRST, SPI_MODE0));
  selectChip();
  digitalWrite(cfg_.pinDc, HIGH);
  for (size_t i = 0; i < count; ++i) {
    spi_.transfer(data[i]);
  }
  deselectChip();
  spi_.endTransaction();
}

void ST7789Driver::setRotation(uint8_t rotation) {
  const uint8_t normalized = rotation % 4;
  uint8_t madCtl = kMadCtlBgr | kMadCtlRgb;

  switch (normalized) {
    case 0:
      madCtl |= kMadCtlMy;
      currentWidth_ = cfg_.width;
      currentHeight_ = cfg_.height;
      break;
    case 1:
      madCtl |= kMadCtlMv;
      currentWidth_ = cfg_.height;
      currentHeight_ = cfg_.width;
      break;
    case 2:
      madCtl |= kMadCtlMx;
      currentWidth_ = cfg_.width;
      currentHeight_ = cfg_.height;
      break;
    case 3:
      madCtl |= (kMadCtlMx | kMadCtlMy | kMadCtlMv);
      currentWidth_ = cfg_.height;
      currentHeight_ = cfg_.width;
      break;
    default:
      break;
  }

  const bool isLandscape = (normalized == 1U) || (normalized == 3U);
  if (isLandscape && cfg_.flipLandscapeVertical) {
    // With MV enabled, MX corresponds to vertical mirror in screen coordinates.
    madCtl ^= kMadCtlMx;
  }

  writeCommand(kCmdMadCtl);
  writeData(&madCtl, 1);
}

}  // namespace display
