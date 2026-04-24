#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>

#include <cstdio>
#include <cstring>

#include "app/AppUiConfig.h"
#include "adc/ADS1115Driver.h"
#include "adc/AdcSensor.h"
#include "board/BoardDebugLed.h"
#include "dac/DacChannel.h"
#include "dac/MCP4725Driver.h"
#include "dac/MultiDacController.h"
#include "diagnostics/I2cScanner.h"
#include "diagnostics/I2cScannerConfig.h"
#include "display/DisplayConfig.h"
#include "display/DisplayFacade.h"
#include "display/ST7789Driver.h"
#include "input/InputDevices.h"

namespace {
arduino::MbedSPI gDisplaySpi(display::config::kDisplaySettings.pinMiso,
                             display::config::kDisplaySettings.pinMosi,
                             display::config::kDisplaySettings.pinSck);
display::ST7789Driver gLowLevelDriver(gDisplaySpi);
display::DisplayFacade gDisplay(gLowLevelDriver);

input::RotaryEncoder gEncoder({2, 3, false, 4});
input::Button gEncoderButton({4, true, false, 20, 450, 800});

constexpr float kDacRefVolts = 3.11F;
constexpr uint8_t kMcp4725Address1 = 0x60;
constexpr uint8_t kMcp4725Address2 = 0x61;
arduino::MbedI2C gDacWire(8, 9);
diagnostics::I2cScanner gI2cScanner(gDacWire);

dac::MCP4725Driver gDacDriver1({kMcp4725Address1, kDacRefVolts}, gDacWire);
dac::MCP4725Driver gDacDriver2({kMcp4725Address2, kDacRefVolts}, gDacWire);
dac::DacChannel gDac1({"DAC-1", gDacDriver1, 1024});
dac::DacChannel gDac2({"DAC-2", gDacDriver2, 2048});
dac::DacChannel *gDacChannels[] = {&gDac1, &gDac2};
dac::MultiDacController gDacController(gDacChannels,
                                        sizeof(gDacChannels) / sizeof(gDacChannels[0]));

constexpr uint8_t kAds1115Address = 0x48;
adc::ADS1115Driver gAdcDriver1(
    {.i2cAddress = kAds1115Address, .gain = adc::Ads1115Gain::Fs6144}, gDacWire);
adc::ADS1115Driver gAdcDriver2(
    {.i2cAddress = kAds1115Address, .gain = adc::Ads1115Gain::Fs4096}, gDacWire);

adc::AdcSensor gVoltageSensor1(gAdcDriver1, {.name = "ADS-DIFF01",
                                             .type = adc::SensorType::Voltage,
                                             .mode = adc::AdcMeasurementMode::Differential,
                                             .positiveChannel = 0,
                                             .negativeChannel = 1,
                                             .divider = {.topOhms = 33000.0F, .bottomOhms = 10000.0F}});
adc::AdcSensor gVoltageSensor2(gAdcDriver2, {.name = "ADS-DIFF23",
                                             .type = adc::SensorType::Voltage,
                                             .mode = adc::AdcMeasurementMode::Differential,
                                             .positiveChannel = 2,
                                             .negativeChannel = 3,
                                             .divider = {.topOhms = 47000.0F, .bottomOhms = 15000.0F}});

bool gUiDirty = true;
bool gUiStaticDrawn = false;
char gStatusText[64] = "System init...";

struct CachedLine {
  char text[80];
  uint16_t color;
  bool valid;
};

constexpr size_t kUiMaxChannels = 8;
CachedLine gDigitInfoLine{{0}, 0, false};
CachedLine gChannelMainLines[kUiMaxChannels]{};
CachedLine gChannelCodeLines[kUiMaxChannels]{};
CachedLine gStatusLine{{0}, 0, false};
CachedLine gAdcLine1{{0}, 0, false};
CachedLine gAdcLine2{{0}, 0, false};

adc::SensorReading gReading1{};
adc::SensorReading gReading2{};
uint32_t gLastAdcReadMs = 0;
constexpr uint32_t kAdcReadPeriodMs = 250;

void emitSpiClockBurst() {
  const auto &cfg = display::config::kDisplaySettings;
  gDisplaySpi.begin();
  gDisplaySpi.beginTransaction(SPISettings(1'000'000, MSBFIRST, SPI_MODE0));
  if (cfg.pinCs != 0xFF) {
    pinMode(cfg.pinCs, OUTPUT);
    digitalWrite(cfg.pinCs, LOW);
  }
  for (uint32_t i = 0; i < 120000; ++i) {
    gDisplaySpi.transfer(static_cast<uint8_t>(i));
  }
  if (cfg.pinCs != 0xFF) {
    digitalWrite(cfg.pinCs, HIGH);
  }
  gDisplaySpi.endTransaction();
}

void setStatus(const char *text) {
  std::strncpy(gStatusText, text, sizeof(gStatusText) - 1);
  gStatusText[sizeof(gStatusText) - 1] = '\0';
  Serial.println(gStatusText);
  gUiDirty = true;
}

void formatCodeWithSelectedDigit(uint16_t code, uint8_t digitsCount,
                                 uint8_t selectedDigitFromRight,
                                 bool highlight, char *out, size_t outSize) {
  if (out == nullptr || outSize == 0) {
    return;
  }

  char digitsBuffer[8] = {0};
  std::snprintf(digitsBuffer, sizeof(digitsBuffer), "%0*u", digitsCount, code);

  size_t outPos = 0;
  const int8_t selectedFromLeft =
      static_cast<int8_t>(digitsCount - selectedDigitFromRight - 1U);
  for (uint8_t i = 0; i < digitsCount && outPos + 1 < outSize; ++i) {
    if (highlight && static_cast<int8_t>(i) == selectedFromLeft && outPos + 3 < outSize) {
      out[outPos++] = '[';
      out[outPos++] = digitsBuffer[i];
      out[outPos++] = ']';
    } else {
      out[outPos++] = digitsBuffer[i];
    }
  }
  out[outPos] = '\0';
}

void drawStaticUi() {
  gDisplay.clear(display::Colors::Black);
  gDisplay.drawText(8, 8, "Multi-DAC MCP4725 Demo", display::Colors::Yellow, display::Colors::Black,
                    1);
  gDisplay.drawText(8, 24, "ENCODER: GP2/GP3, BUTTON: GP4", display::Colors::White,
                    display::Colors::Black, 1);
  gDisplay.drawText(8, 38, "Short click: digit, Long: active DAC", display::Colors::White,
                    display::Colors::Black, 1);
  gDisplay.drawRect(6, 178, static_cast<int16_t>(gDisplay.width() - 12), 54, display::Colors::Gray);
  gDisplay.drawText(12, 186, "Status:", display::Colors::Magenta, display::Colors::Black, 1);
  gDisplay.drawText(8, 154, "ADC ADS1115:", display::Colors::Cyan, display::Colors::Black, 1);
  gUiStaticDrawn = true;
}

void resetDynamicCache() {
  gDigitInfoLine.valid = false;
  gStatusLine.valid = false;
  for (size_t i = 0; i < kUiMaxChannels; ++i) {
    gChannelMainLines[i].valid = false;
    gChannelCodeLines[i].valid = false;
  }
  gAdcLine1.valid = false;
  gAdcLine2.valid = false;
}

void drawCachedLine(int16_t x, int16_t y, int16_t clearWidth, CachedLine &cache,
                    const char *text, uint16_t fg, uint16_t bg) {
  if (text == nullptr) {
    return;
  }

  const bool textChanged = !cache.valid || std::strncmp(cache.text, text, sizeof(cache.text)) != 0;
  const bool colorChanged = !cache.valid || cache.color != fg;
  if (!textChanged && !colorChanged) {
    return;
  }

  gDisplay.fillRect(x, y, clearWidth, 8, bg);
  gDisplay.drawText(x, y, text, fg, bg, 1);

  std::strncpy(cache.text, text, sizeof(cache.text) - 1);
  cache.text[sizeof(cache.text) - 1] = '\0';
  cache.color = fg;
  cache.valid = true;
}

void drawDynamicUi() {
  if (!gUiStaticDrawn) {
    drawStaticUi();
  }

#if !APP_UI_ENABLE_DIRTY_LINE_REDRAW
  // Legacy mode: refresh full dynamic zones.
  gDisplay.fillRect(8, 56, static_cast<int16_t>(gDisplay.width() - 16), 116, display::Colors::Black);
  gDisplay.fillRect(12, 202, static_cast<int16_t>(gDisplay.width() - 24), 16, display::Colors::Black);
#endif

  const dac::DacChannel *active = gDacController.activeChannel();
  const uint8_t activeDigit = gDacController.activeDigitIndex();
  char digitInfo[48];
  std::snprintf(digitInfo, sizeof(digitInfo), "Edit digit weight: %u", gDacController.activeDigitWeight());

#if APP_UI_ENABLE_DIRTY_LINE_REDRAW
  drawCachedLine(8, 56, static_cast<int16_t>(gDisplay.width() - 16), gDigitInfoLine, digitInfo,
                 display::Colors::Cyan, display::Colors::Black);
#else
  gDisplay.drawText(8, 56, digitInfo, display::Colors::Cyan, display::Colors::Black, 1);
#endif

  for (size_t i = 0; i < gDacController.channelCount(); ++i) {
    const dac::DacChannel *channel = gDacController.channel(i);
    if (channel == nullptr) {
      continue;
    }

    const bool isActive = (channel == active);
    const uint16_t fg = isActive ? display::Colors::Green : display::Colors::White;
    const uint16_t bg = display::Colors::Black;

    char line[64];
    const uint32_t millivolts = static_cast<uint32_t>(channel->voltage() * 1000.0F + 0.5F);
    const uint16_t percents = static_cast<uint16_t>(channel->percent() + 0.5F);
    std::snprintf(line, sizeof(line), "%c %s  %4lumV  %3u%%",
                  isActive ? '>' : ' ', channel->name(),
                  static_cast<unsigned long>(millivolts), percents);
    const int16_t mainY = static_cast<int16_t>(78 + i * 48);
#if APP_UI_ENABLE_DIRTY_LINE_REDRAW
    if (i < kUiMaxChannels) {
      drawCachedLine(8, mainY, static_cast<int16_t>(gDisplay.width() - 16), gChannelMainLines[i],
                     line, fg, bg);
    } else {
      gDisplay.drawText(8, mainY, line, fg, bg, 1);
    }
#else
    gDisplay.drawText(8, mainY, line, fg, bg, 1);
#endif

    char codeText[24];
    formatCodeWithSelectedDigit(channel->code(), channel->digitsCount(), activeDigit, isActive,
                                codeText, sizeof(codeText));

    char codeLine[48];
    std::snprintf(codeLine, sizeof(codeLine), "Code: %s / %u", codeText, channel->maxCode());
    const int16_t codeY = static_cast<int16_t>(94 + i * 48);
#if APP_UI_ENABLE_DIRTY_LINE_REDRAW
    if (i < kUiMaxChannels) {
      drawCachedLine(24, codeY, static_cast<int16_t>(gDisplay.width() - 32), gChannelCodeLines[i],
                     codeLine, fg, bg);
    } else {
      gDisplay.drawText(24, codeY, codeLine, fg, bg, 1);
    }
#else
    gDisplay.drawText(24, codeY, codeLine, fg, bg, 1);
#endif
  }

  char adcLine1[80];
  char adcLine2[80];
  if (gReading1.ok) {
    const uint32_t milliVolts = static_cast<uint32_t>(gReading1.value * 1000.0F + 0.5F);
    std::snprintf(adcLine1, sizeof(adcLine1), "%s AIN0-AIN1 G=6.144 DIV=33k/10k: %lumV",
                  gReading1.name, static_cast<unsigned long>(milliVolts));
  } else {
    std::snprintf(adcLine1, sizeof(adcLine1), "%s AIN0-AIN1 G=6.144 DIV=33k/10k: read error",
                  gVoltageSensor1.config().name);
  }

  if (gReading2.ok) {
    const uint32_t milliVolts = static_cast<uint32_t>(gReading2.value * 1000.0F + 0.5F);
    std::snprintf(adcLine2, sizeof(adcLine2), "%s AIN2-AIN3 G=4.096 DIV=47k/15k: %lumV",
                  gReading2.name, static_cast<unsigned long>(milliVolts));
  } else {
    std::snprintf(adcLine2, sizeof(adcLine2), "%s AIN2-AIN3 G=4.096 DIV=47k/15k: read error",
                  gVoltageSensor2.config().name);
  }

#if APP_UI_ENABLE_DIRTY_LINE_REDRAW
  drawCachedLine(8, 164, static_cast<int16_t>(gDisplay.width() - 16), gAdcLine1, adcLine1,
                 display::Colors::White, display::Colors::Black);
  drawCachedLine(8, 172, static_cast<int16_t>(gDisplay.width() - 16), gAdcLine2, adcLine2,
                 display::Colors::White, display::Colors::Black);
#else
  gDisplay.drawText(8, 164, adcLine1, display::Colors::White, display::Colors::Black, 1);
  gDisplay.drawText(8, 172, adcLine2, display::Colors::White, display::Colors::Black, 1);
#endif

#if APP_UI_ENABLE_DIRTY_LINE_REDRAW
  drawCachedLine(12, 202, static_cast<int16_t>(gDisplay.width() - 24), gStatusLine, gStatusText,
                 display::Colors::White, display::Colors::Black);
#else
  gDisplay.drawText(12, 202, gStatusText, display::Colors::White, display::Colors::Black, 1);
#endif

  gUiDirty = false;
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(300);

  board_debug::rawPinProbeBurst();
  delay(100);
  board_debug::init();
  board_debug::fastStartupBlink();

  emitSpiClockBurst();
  delay(50);

  gDacWire.begin();

  if (!gDisplay.begin()) {
    while (true) {
      delay(1000);
    }
  }

#if DIAGNOSTICS_I2C_SCANNER_ENABLE
  const diagnostics::I2cScanResult i2cScan = gI2cScanner.scan();
  gI2cScanner.printToSerial(i2cScan);
  gI2cScanner.drawToDisplay(gDisplay, i2cScan);
  delay(DIAGNOSTICS_I2C_SCANNER_SCREEN_HOLD_MS);
#endif

  gEncoder.begin();
  gEncoderButton.begin();

  if (!gDacController.begin()) {
    setStatus("DAC init error: check I2C and addr");
  } else {
    setStatus("Ready: rotate encoder to change DAC");
  }

  const bool adcOk1 = gVoltageSensor1.begin();
  const bool adcOk2 = gVoltageSensor2.begin();
  if (!adcOk1 || !adcOk2) {
    setStatus("ADC init warning: check ADS1115 wiring");
  }

  gReading1 = gVoltageSensor1.read();
  gReading2 = gVoltageSensor2.read();
  gLastAdcReadMs = millis();

  drawStaticUi();
  resetDynamicCache();
  drawDynamicUi();
}

void loop() {
  board_debug::slowHeartbeat();

  const int8_t encoderStep = gEncoder.update();
  if (encoderStep != 0) {
    if (gDacController.adjustActiveByDigitSteps(encoderStep)) {
      setStatus(encoderStep > 0 ? "Value increased" : "Value decreased");
    } else {
      setStatus("DAC write failed");
    }
  }

  const input::ButtonEventType buttonEvent = gEncoderButton.update();
  if (buttonEvent == input::ButtonEventType::LongPressed) {
    gDacController.selectNextChannel();
    setStatus("Active DAC switched");
  } else if (buttonEvent == input::ButtonEventType::Clicked) {
    gDacController.selectNextDigit();
    setStatus("Edit digit changed");
  }

  const uint32_t nowMs = millis();
  if (nowMs - gLastAdcReadMs >= kAdcReadPeriodMs) {
    gLastAdcReadMs = nowMs;
    gReading1 = gVoltageSensor1.read();
    gReading2 = gVoltageSensor2.read();
    gUiDirty = true;

    if (gReading1.ok && gReading2.ok) {
      const uint32_t mv1 = static_cast<uint32_t>(gReading1.value * 1000.0F + 0.5F);
      const uint32_t mv2 = static_cast<uint32_t>(gReading2.value * 1000.0F + 0.5F);
      Serial.print("[ADC] ");
      Serial.print(gReading1.name);
      Serial.print(": ");
      Serial.print(static_cast<unsigned long>(mv1));
      Serial.print("mV, ");
      Serial.print(gReading2.name);
      Serial.print(": ");
      Serial.print(static_cast<unsigned long>(mv2));
      Serial.println("mV");
    } else {
      Serial.println("[ADC] read error");
    }
  }

  if (gUiDirty) {
    drawDynamicUi();
  }

  delay(1);
}