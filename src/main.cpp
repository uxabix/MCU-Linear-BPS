#include <Arduino.h>
#include <SPI.h>

#include "board/BoardDebugLed.h"
#include "display/DisplayConfig.h"
#include "display/DisplayFacade.h"
#include "display/ST7789Driver.h"

namespace {
arduino::MbedSPI gDisplaySpi(display::config::kDisplaySettings.pinMiso,
                             display::config::kDisplaySettings.pinMosi,
                             display::config::kDisplaySettings.pinSck);
display::ST7789Driver gLowLevelDriver(gDisplaySpi);
display::DisplayFacade gDisplay(gLowLevelDriver);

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

  // Bring-up test pattern: if this is not visible, issue is in wiring or low-level SPI.
  gDisplay.clear(display::Colors::Red);
  delay(700);
  gDisplay.clear(display::Colors::Green);
  delay(700);
  gDisplay.clear(display::Colors::Blue);
  delay(700);
}

void loop() {
  board_debug::slowHeartbeat();

  gDisplay.fillRect(10, 10, 220, 300, display::Colors::Black);
  gDisplay.drawRect(10, 10, 220, 300, display::Colors::White);
  gDisplay.drawText(20, 24, "ST7789V test", display::Colors::Yellow,
                    display::Colors::Black, 2);
  gDisplay.drawText(20, 58, "If you see this,", display::Colors::White,
                    display::Colors::Black, 1);
  gDisplay.drawText(20, 74, "SPI works.", display::Colors::White,
                    display::Colors::Black, 1);
  delay(1500);
}