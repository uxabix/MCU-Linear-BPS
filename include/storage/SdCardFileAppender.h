#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <mbed.h>

namespace storage {

class SdCardFileAppender {
 public:
  struct Config {
    uint8_t chipSelectPin{22};
    const char *filePath{"/counter.txt"};
    uint32_t spiClockHz{4'000'000};
    uint32_t remountRetryMs{500};
    // Optional external mutex that protects the shared SPI bus.
    // Pass the same mutex that other SPI consumers (e.g. display) lock
    // around their bus operations to serialize access.
    rtos::Mutex *spiBusMutex{nullptr};
    // Optional list of CS pins of other SPI peripherals on the same bus
    // that must be forced HIGH while we talk to the SD card.
    const uint8_t *otherChipSelectPins{nullptr};
    uint8_t otherChipSelectPinsCount{0};
  };

  enum class AppendResult : uint8_t {
    Ok,
    CardMissing,
    CardFull,
    WriteError,
    InvalidArgument,
  };

  explicit SdCardFileAppender(const Config &config);

  bool begin();
  bool isMounted();
  AppendResult appendLine(const char *line);

 private:
  bool mountLocked(uint32_t nowMs);
  void markUnmountedLocked();

  Config config_;
  mutable rtos::Mutex mutex_;
  bool mounted_{false};
  uint32_t lastMountAttemptMs_{0};
};

const char *toString(SdCardFileAppender::AppendResult result);

}  // namespace storage
