#include <Arduino.h>
#include <SPI.h>
#include <cstring>

#include "board/BoardDebugLed.h"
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

constexpr size_t kEventLogDepth = 10;
constexpr size_t kEventTextMax = 34;
char gEventLog[kEventLogDepth][kEventTextMax]{};
size_t gEventLogCount = 0;
bool gUiDirty = true;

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

void pushEvent(const char *eventText) {
  if (gEventLogCount < kEventLogDepth) {
    std::strncpy(gEventLog[gEventLogCount], eventText, kEventTextMax - 1);
    gEventLog[gEventLogCount][kEventTextMax - 1] = '\0';
    ++gEventLogCount;
  } else {
    for (size_t i = 1; i < kEventLogDepth; ++i) {
      std::strncpy(gEventLog[i - 1], gEventLog[i], kEventTextMax);
    }
    std::strncpy(gEventLog[kEventLogDepth - 1], eventText, kEventTextMax - 1);
    gEventLog[kEventLogDepth - 1][kEventTextMax - 1] = '\0';
  }
  Serial.println(eventText);
  gUiDirty = true;
}

void drawUi() {
  gDisplay.clear(display::Colors::Black);
  gDisplay.drawText(12, 12, "Input demo", display::Colors::Yellow, display::Colors::Black, 2);
  gDisplay.drawText(12, 42, "Encoder A/B: GP2/GP3", display::Colors::White, display::Colors::Black, 1);
  gDisplay.drawText(12, 56, "Button: GP4", display::Colors::White, display::Colors::Black, 1);
  gDisplay.drawText(12, 68, "LongPress: 800ms", display::Colors::White, display::Colors::Black, 1);

  char positionText[32];
  snprintf(positionText, sizeof(positionText), "Position: %ld", static_cast<long>(gEncoder.position()));
  gDisplay.drawText(12, 82, positionText, display::Colors::Cyan, display::Colors::Black, 1);

  gDisplay.drawRect(8, 96, 224, 212, display::Colors::Gray);
  gDisplay.drawText(14, 104, "Events:", display::Colors::Green, display::Colors::Black, 1);
  for (size_t i = 0; i < gEventLogCount; ++i) {
    gDisplay.drawText(14, 120 + static_cast<int16_t>(i * 18), gEventLog[i], display::Colors::White,
                      display::Colors::Black, 1);
  }
  gUiDirty = false;
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(300);

  // First-level board probe: explicit square wave on debug LED pin.
  board_debug::rawPinProbeBurst();
  delay(100);

  board_debug::init();
  board_debug::fastStartupBlink();

  // Hard SPI probe: should produce a visible SCK burst on oscilloscope.
  emitSpiClockBurst();
  delay(50);

  if (!gDisplay.begin()) {
    while (true) {
      delay(1000);
    }
  }

  gEncoder.begin();
  gEncoderButton.begin();

  pushEvent("Ready: rotate or press.");
  pushEvent("BTN: click=release, long=instant");
  drawUi();
}

void loop() {
  board_debug::slowHeartbeat();

  const int8_t encoderStep = gEncoder.update();
  if (encoderStep > 0) {
    pushEvent("ENCODER: CW");
  } else if (encoderStep < 0) {
    pushEvent("ENCODER: CCW");
  }

  const input::ButtonEventType buttonEvent = gEncoderButton.update();
  if (buttonEvent == input::ButtonEventType::LongPressed) {
    pushEvent("BUTTON: LONG PRESS");
  } else if (buttonEvent == input::ButtonEventType::Clicked) {
    pushEvent("BUTTON: CLICKED");
  } else if (buttonEvent == input::ButtonEventType::Released) {
    pushEvent("BUTTON: RELEASED");
  }

  if (gUiDirty) {
    drawUi();
  }

  delay(1);
}