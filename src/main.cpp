#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <mbed.h>

#include <cstdio>
#include <cstring>

#include "app/AppUiConfig.h"
#include "adc/ADS1115Driver.h"
#include "adc/AdcSensor.h"
#include "adc/RP2040AdcDriver.h"
#include "audio/ActiveBuzzer.h"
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
#include "storage/SdCardFileAppender.h"

namespace {
using namespace std::chrono_literals;

// Display and SD share one physical SPI bus on the Pico (SCK=GP18, MOSI=GP19,
// MISO=GP16). Use the single global SPI instance for both, otherwise two
// separate SPIClass objects fight over the same hardware peripheral.
display::ST7789Driver gLowLevelDriver(SPI);
display::DisplayFacade gDisplay(gLowLevelDriver);

constexpr uint8_t kSdChipSelectPin = 22;
constexpr uint8_t kBuzzerPin = 5;

input::RotaryEncoder gEncoder({2, 3, false, 4});
input::Button gEncoderButton({4, true, false, 20, 450, 800});
audio::ActiveBuzzer gBuzzer({.pin = kBuzzerPin, .activeHigh = true});
constexpr audio::BuzzerPattern kStartupBuzzerPattern{.onMs = 90, .offMs = 110, .repeats = 3};
constexpr uint16_t kLongPressBeepMs = 80;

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

adc::RP2040AdcDriver gRp2040AdcDriver({.referenceVoltage = 3.3F});
adc::AdcSensor gThermistorSensor(gRp2040AdcDriver, {.name = "RP2040-TH0",
                                                    .type = adc::SensorType::Temperature,
                                                    .mode = adc::AdcMeasurementMode::SingleEnded,
                                                    .positiveChannel = 0,
                                                    .thermistor =
                                                        {
                                                            .seriesResistorOhms = 10000.0F,
                                                            .nominalResistanceOhms = 10000.0F,
                                                            .nominalTemperatureC = 25.0F,
                                                            .beta = 3950.0F,
                                                            .referenceVoltage = 3.3F,
                                                            .thermistorToGround = true,
                                                        },
                                                    .temperatureUnit = adc::TemperatureUnit::Celsius});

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
adc::SensorReading gReadingThermistor{};
constexpr uint32_t kAdcReadPeriodMs = 250;

rtos::Mutex gI2cMutex;
rtos::Mutex gStateMutex;
rtos::Mutex gSerialMutex;
rtos::Mutex gInputMutex;
rtos::Mutex gSpiBusMutex;
rtos::Mutex gBuzzerMutex;

constexpr uint8_t kSpiOtherCsPins[] = {display::config::kDisplaySettings.pinCs};

rtos::Thread gInputThread;
rtos::Thread gControlThread;
rtos::Thread gAdcThread;
rtos::Thread gUiThread;
rtos::Thread gHeartbeatThread;
rtos::Thread gSdLogThread;
rtos::Thread gBuzzerThread;

storage::SdCardFileAppender gSdAppender({
    .chipSelectPin = kSdChipSelectPin,
    .filePath = "/counter.txt",
    .spiClockHz = 4'000'000,
    .remountRetryMs = 500,
    .spiBusMutex = &gSpiBusMutex,
    .otherChipSelectPins = kSpiOtherCsPins,
    .otherChipSelectPinsCount = sizeof(kSpiOtherCsPins) / sizeof(kSpiOtherCsPins[0]),
});

int32_t gPendingEncoderSteps = 0;
bool gPendingClick = false;
bool gPendingLongPress = false;

void preInitChipSelects() {
  const auto &cfg = display::config::kDisplaySettings;
  if (cfg.pinCs != 0xFF) {
    pinMode(cfg.pinCs, OUTPUT);
    digitalWrite(cfg.pinCs, HIGH);
  }
  pinMode(kSdChipSelectPin, OUTPUT);
  digitalWrite(kSdChipSelectPin, HIGH);
}

void emitSpiClockBurst() {
  const auto &cfg = display::config::kDisplaySettings;
  SPI.begin();
  SPI.beginTransaction(SPISettings(1'000'000, MSBFIRST, SPI_MODE0));
  digitalWrite(kSdChipSelectPin, HIGH);
  if (cfg.pinCs != 0xFF) {
    digitalWrite(cfg.pinCs, LOW);
  }
  for (uint32_t i = 0; i < 120000; ++i) {
    SPI.transfer(static_cast<uint8_t>(i));
  }
  if (cfg.pinCs != 0xFF) {
    digitalWrite(cfg.pinCs, HIGH);
  }
  SPI.endTransaction();
}

void setStatus(const char *text) {
  gStateMutex.lock();
  std::strncpy(gStatusText, text, sizeof(gStatusText) - 1);
  gStatusText[sizeof(gStatusText) - 1] = '\0';
  gUiDirty = true;
  gStateMutex.unlock();

  gSerialMutex.lock();
  Serial.println(gStatusText);
  gSerialMutex.unlock();
}

void requestBuzzerBeep(uint16_t durationMs) {
  gBuzzerMutex.lock();
  gBuzzer.beep(durationMs);
  gBuzzerMutex.unlock();
}

void requestBuzzerPattern(const audio::BuzzerPattern &pattern) {
  gBuzzerMutex.lock();
  gBuzzer.playPattern(pattern);
  gBuzzerMutex.unlock();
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
    if (gReadingThermistor.ok) {
      std::snprintf(adcLine2, sizeof(adcLine2),
                    "%s AIN2-AIN3 G=4.096 DIV=47k/15k: %lumV  TH: %.1fC",
                    gReading2.name, static_cast<unsigned long>(milliVolts), gReadingThermistor.value);
    } else {
      std::snprintf(adcLine2, sizeof(adcLine2),
                    "%s AIN2-AIN3 G=4.096 DIV=47k/15k: %lumV  TH: read error",
                    gReading2.name, static_cast<unsigned long>(milliVolts));
    }
  } else {
    if (gReadingThermistor.ok) {
      std::snprintf(adcLine2, sizeof(adcLine2),
                    "%s AIN2-AIN3 G=4.096 DIV=47k/15k: read error  TH: %.1fC",
                    gVoltageSensor2.config().name, gReadingThermistor.value);
    } else {
      std::snprintf(adcLine2, sizeof(adcLine2),
                    "%s AIN2-AIN3 G=4.096 DIV=47k/15k: read error  TH: read error",
                    gVoltageSensor2.config().name);
    }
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

void inputTask() {
  for (;;) {
    const int8_t encoderStep = gEncoder.update();
    if (encoderStep != 0) {
      gInputMutex.lock();
      gPendingEncoderSteps += encoderStep;
      gInputMutex.unlock();
    }

    const input::ButtonEventType buttonEvent = gEncoderButton.update();
    if (buttonEvent == input::ButtonEventType::LongPressed) {
      gInputMutex.lock();
      gPendingLongPress = true;
      gInputMutex.unlock();
    } else if (buttonEvent == input::ButtonEventType::Clicked) {
      gInputMutex.lock();
      gPendingClick = true;
      gInputMutex.unlock();
    }

    rtos::ThisThread::sleep_for(1ms);
  }
}

void controlTask() {
  for (;;) {
    int32_t encoderSteps = 0;
    bool click = false;
    bool longPress = false;
    gInputMutex.lock();
    encoderSteps = gPendingEncoderSteps;
    gPendingEncoderSteps = 0;
    click = gPendingClick;
    longPress = gPendingLongPress;
    gPendingClick = false;
    gPendingLongPress = false;
    gInputMutex.unlock();

    if (encoderSteps != 0) {
      const int8_t direction = encoderSteps > 0 ? 1 : -1;
      int32_t remaining = encoderSteps > 0 ? encoderSteps : -encoderSteps;
      bool ok = true;
      gI2cMutex.lock();
      gStateMutex.lock();
      while (remaining > 0) {
        ok = ok && gDacController.adjustActiveByDigitSteps(direction);
        --remaining;
      }
      gUiDirty = true;
      gStateMutex.unlock();
      gI2cMutex.unlock();
      setStatus(ok ? (encoderSteps > 0 ? "Value increased" : "Value decreased") : "DAC write failed");
    } else if (longPress) {
      gStateMutex.lock();
      gDacController.selectNextChannel();
      gUiDirty = true;
      gStateMutex.unlock();
      requestBuzzerBeep(kLongPressBeepMs);
      setStatus("Active DAC switched");
    } else if (click) {
      gStateMutex.lock();
      gDacController.selectNextDigit();
      gUiDirty = true;
      gStateMutex.unlock();
      setStatus("Edit digit changed");
    }

    rtos::ThisThread::sleep_for(5ms);
  }
}

void adcTask() {
  for (;;) {
    rtos::ThisThread::sleep_for(std::chrono::milliseconds(kAdcReadPeriodMs));

    gI2cMutex.lock();
    const adc::SensorReading reading1 = gVoltageSensor1.read();
    const adc::SensorReading reading2 = gVoltageSensor2.read();
    gI2cMutex.unlock();
    const adc::SensorReading thermistorReading = gThermistorSensor.read();

    gStateMutex.lock();
    gReading1 = reading1;
    gReading2 = reading2;
    gReadingThermistor = thermistorReading;
    gUiDirty = true;
    gStateMutex.unlock();

    gSerialMutex.lock();
    if (reading1.ok && reading2.ok && thermistorReading.ok) {
      const uint32_t mv1 = static_cast<uint32_t>(reading1.value * 1000.0F + 0.5F);
      const uint32_t mv2 = static_cast<uint32_t>(reading2.value * 1000.0F + 0.5F);
      Serial.print("[ADC] ");
      Serial.print(reading1.name);
      Serial.print(": ");
      Serial.print(static_cast<unsigned long>(mv1));
      Serial.print("mV, ");
      Serial.print(reading2.name);
      Serial.print(": ");
      Serial.print(static_cast<unsigned long>(mv2));
      Serial.print("mV, ");
      Serial.print(thermistorReading.name);
      Serial.print(": ");
      Serial.print(thermistorReading.value, 1);
      Serial.println("C");
    } else {
      Serial.print("[ADC] read error");
      if (!reading1.ok) {
        Serial.print(" [");
        Serial.print(gVoltageSensor1.config().name);
        Serial.print("]");
      }
      if (!reading2.ok) {
        Serial.print(" [");
        Serial.print(gVoltageSensor2.config().name);
        Serial.print("]");
      }
      if (!thermistorReading.ok) {
        Serial.print(" [");
        Serial.print(gThermistorSensor.config().name);
        Serial.print("]");
      }
      Serial.println();
    }
    gSerialMutex.unlock();
  }
}

void uiTask() {
  for (;;) {
    bool needDraw = false;
    gStateMutex.lock();
    needDraw = gUiDirty;
    if (needDraw) {
      gUiDirty = false;
    }
    gStateMutex.unlock();

    if (needDraw) {
      if (gSpiBusMutex.trylock()) {
        digitalWrite(kSdChipSelectPin, HIGH);
        drawDynamicUi();
        gSpiBusMutex.unlock();
      } else {
        gStateMutex.lock();
        gUiDirty = true;
        gStateMutex.unlock();
      }
    }
    rtos::ThisThread::sleep_for(20ms);
  }
}

void heartbeatTask() {
  for (;;) {
    board_debug::slowHeartbeat();
    rtos::ThisThread::sleep_for(50ms);
  }
}

void sdLogTask() {
  uint32_t counter = 0;
  for (;;) {
    char line[32];
    std::snprintf(line, sizeof(line), "%lu", static_cast<unsigned long>(counter));
    const storage::SdCardFileAppender::AppendResult result = gSdAppender.appendLine(line);

    gSerialMutex.lock();
    if (result == storage::SdCardFileAppender::AppendResult::Ok) {
      Serial.print("[SD] appended: ");
      Serial.println(line);
      ++counter;
    } else {
      Serial.print("[SD] append failed: ");
      Serial.println(storage::toString(result));
    }
    gSerialMutex.unlock();

    rtos::ThisThread::sleep_for(1000ms);
  }
}

void buzzerTask() {
  rtos::ThisThread::sleep_for(2000ms);
  requestBuzzerPattern(kStartupBuzzerPattern);

  for (;;) {
    gBuzzerMutex.lock();
    gBuzzer.update();
    gBuzzerMutex.unlock();
    rtos::ThisThread::sleep_for(5ms);
  }
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(300);

  board_debug::rawPinProbeBurst();
  delay(100);
  board_debug::init();
  board_debug::fastStartupBlink();

  preInitChipSelects();
  emitSpiClockBurst();
  delay(50);

  gDacWire.begin();

  gSpiBusMutex.lock();
  digitalWrite(kSdChipSelectPin, HIGH);
  const bool displayOk = gDisplay.begin();
  gSpiBusMutex.unlock();
  if (!displayOk) {
    while (true) {
      delay(1000);
    }
  }

#if DIAGNOSTICS_I2C_SCANNER_ENABLE
  const diagnostics::I2cScanResult i2cScan = gI2cScanner.scan();
  gI2cScanner.printToSerial(i2cScan);
  gSpiBusMutex.lock();
  digitalWrite(kSdChipSelectPin, HIGH);
  gI2cScanner.drawToDisplay(gDisplay, i2cScan);
  gSpiBusMutex.unlock();
  delay(DIAGNOSTICS_I2C_SCANNER_SCREEN_HOLD_MS);
#endif

  gEncoder.begin();
  gEncoderButton.begin();
  gBuzzer.begin();
  const bool sdMountedAtBoot = gSdAppender.begin();

  gI2cMutex.lock();
  const bool dacOk = gDacController.begin();
  const bool adcOk1 = gVoltageSensor1.begin();
  const bool adcOk2 = gVoltageSensor2.begin();
  gReading1 = gVoltageSensor1.read();
  gReading2 = gVoltageSensor2.read();
  gI2cMutex.unlock();
  const bool adcOkThermistor = gThermistorSensor.begin();
  gReadingThermistor = gThermistorSensor.read();

  if (!dacOk) {
    setStatus("DAC init error: check I2C and addr");
  } else {
    setStatus("Ready: rotate encoder to change DAC");
  }
  if (!adcOk1 || !adcOk2 || !adcOkThermistor) {
    setStatus("ADC init warning: check ADS1115/RP2040 ADC");
  }
  if (!sdMountedAtBoot) {
    setStatus("SD not mounted: insert/reinsert card");
  }

  gSpiBusMutex.lock();
  digitalWrite(kSdChipSelectPin, HIGH);
  drawStaticUi();
  resetDynamicCache();
  drawDynamicUi();
  gSpiBusMutex.unlock();

  gInputThread.start(inputTask);
  gControlThread.start(controlTask);
  gAdcThread.start(adcTask);
  gUiThread.start(uiTask);
  gHeartbeatThread.start(heartbeatTask);
  gSdLogThread.start(sdLogTask);
  gBuzzerThread.start(buzzerTask);
}

void loop() {
  rtos::ThisThread::sleep_for(1000ms);
}