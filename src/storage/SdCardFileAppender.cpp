#include "storage/SdCardFileAppender.h"

#include <SD.h>
#include <cstdio>
#include <cstring>

namespace storage {
namespace {

class BusGuard {
 public:
  explicit BusGuard(rtos::Mutex *busMutex) : busMutex_(busMutex) {
    if (busMutex_ != nullptr) {
      busMutex_->lock();
    }
  }

  ~BusGuard() {
    if (busMutex_ != nullptr) {
      busMutex_->unlock();
    }
  }

  BusGuard(const BusGuard &) = delete;
  BusGuard &operator=(const BusGuard &) = delete;

 private:
  rtos::Mutex *busMutex_;
};

void deselectOtherDevices(const SdCardFileAppender::Config &cfg) {
  if (cfg.otherChipSelectPins == nullptr) {
    return;
  }
  for (uint8_t i = 0; i < cfg.otherChipSelectPinsCount; ++i) {
    const uint8_t pin = cfg.otherChipSelectPins[i];
    if (pin == 0xFF) {
      continue;
    }
    pinMode(pin, OUTPUT);
    digitalWrite(pin, HIGH);
  }
}

}  // namespace

SdCardFileAppender::SdCardFileAppender(const Config &config) : config_(config) {}

bool SdCardFileAppender::begin() {
  mutex_.lock();
  const bool ok = mountLocked(millis());
  mutex_.unlock();
  return ok;
}

bool SdCardFileAppender::isMounted() {
  mutex_.lock();
  const bool mounted = mounted_;
  mutex_.unlock();
  return mounted;
}

SdCardFileAppender::AppendResult SdCardFileAppender::appendLine(const char *line) {
  if (line == nullptr || std::strlen(line) == 0U) {
    return AppendResult::InvalidArgument;
  }

  mutex_.lock();
  const uint32_t nowMs = millis();
  if (!mountLocked(nowMs)) {
    mutex_.unlock();
    return AppendResult::CardMissing;
  }

  const size_t lineLen = std::strlen(line);

  size_t writtenBody = 0;
  size_t writtenNl = 0;
  bool openedOk = false;
  bool writeAttempted = false;
  {
    BusGuard busGuard(config_.spiBusMutex);
    deselectOtherDevices(config_);

    File file = SD.open(config_.filePath, FILE_WRITE);
    if (file) {
      openedOk = true;
      writeAttempted = true;
      writtenBody = file.write(line, lineLen);
      writtenNl = file.write("\n", 1U);
      file.flush();
      file.close();
    }
  }

  if (!openedOk) {
    markUnmountedLocked();
    if (!mountLocked(nowMs)) {
      mutex_.unlock();
      return AppendResult::CardMissing;
    }

    {
      BusGuard busGuard(config_.spiBusMutex);
      deselectOtherDevices(config_);

      File file = SD.open(config_.filePath, FILE_WRITE);
      if (file) {
        openedOk = true;
        writeAttempted = true;
        writtenBody = file.write(line, lineLen);
        writtenNl = file.write("\n", 1U);
        file.flush();
        file.close();
      }
    }
  }

  if (!openedOk || !writeAttempted) {
    mutex_.unlock();
    return AppendResult::CardMissing;
  }

  if (writtenBody != lineLen || writtenNl != 1U) {
    markUnmountedLocked();
    mutex_.unlock();
    return AppendResult::WriteError;
  }

  mutex_.unlock();
  return AppendResult::Ok;
}

bool SdCardFileAppender::mountLocked(uint32_t nowMs) {
  if (mounted_) {
    return true;
  }

  if ((nowMs - lastMountAttemptMs_) < config_.remountRetryMs) {
    return false;
  }
  lastMountAttemptMs_ = nowMs;

  pinMode(config_.chipSelectPin, OUTPUT);
  digitalWrite(config_.chipSelectPin, HIGH);

  BusGuard busGuard(config_.spiBusMutex);
  deselectOtherDevices(config_);
  SPI.begin();
  mounted_ = SD.begin(config_.spiClockHz, config_.chipSelectPin);
  return mounted_;
}

void SdCardFileAppender::markUnmountedLocked() { mounted_ = false; }

const char *toString(SdCardFileAppender::AppendResult result) {
  switch (result) {
    case SdCardFileAppender::AppendResult::Ok:
      return "ok";
    case SdCardFileAppender::AppendResult::CardMissing:
      return "card-missing";
    case SdCardFileAppender::AppendResult::CardFull:
      return "card-full";
    case SdCardFileAppender::AppendResult::WriteError:
      return "write-error";
    case SdCardFileAppender::AppendResult::InvalidArgument:
      return "invalid-argument";
    default:
      return "unknown";
  }
}

}  // namespace storage
