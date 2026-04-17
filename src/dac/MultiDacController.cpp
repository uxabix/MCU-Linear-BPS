#include "dac/MultiDacController.h"

namespace dac {

MultiDacController::MultiDacController(DacChannel **channels, size_t channelCount)
    : channels_(channels), channelCount_(channelCount) {}

bool MultiDacController::begin() {
  if (channels_ == nullptr || channelCount_ == 0) {
    return false;
  }

  bool allOk = true;
  for (size_t i = 0; i < channelCount_; ++i) {
    if (channels_[i] == nullptr || !channels_[i]->begin()) {
      allOk = false;
    }
  }

  activeIndex_ = 0;
  activeDigitIndex_ = 0;
  return allOk;
}

size_t MultiDacController::channelCount() const { return channelCount_; }

size_t MultiDacController::activeIndex() const { return activeIndex_; }

uint8_t MultiDacController::activeDigitIndex() const { return activeDigitIndex_; }

uint16_t MultiDacController::activeDigitWeight() const {
  return pow10(activeDigitIndex_);
}

DacChannel *MultiDacController::activeChannel() {
  return channelCount_ == 0 ? nullptr : channels_[activeIndex_];
}

const DacChannel *MultiDacController::activeChannel() const {
  return channelCount_ == 0 ? nullptr : channels_[activeIndex_];
}

DacChannel *MultiDacController::channel(size_t index) {
  if (index >= channelCount_) {
    return nullptr;
  }
  return channels_[index];
}

const DacChannel *MultiDacController::channel(size_t index) const {
  if (index >= channelCount_) {
    return nullptr;
  }
  return channels_[index];
}

void MultiDacController::selectNextChannel() {
  if (channelCount_ == 0) {
    return;
  }
  activeIndex_ = (activeIndex_ + 1U) % channelCount_;
  const DacChannel *selected = activeChannel();
  if (selected != nullptr && activeDigitIndex_ >= selected->digitsCount()) {
    activeDigitIndex_ = static_cast<uint8_t>(selected->digitsCount() - 1U);
  }
}

void MultiDacController::selectPreviousChannel() {
  if (channelCount_ == 0) {
    return;
  }
  activeIndex_ = (activeIndex_ == 0) ? (channelCount_ - 1U) : (activeIndex_ - 1U);
  const DacChannel *selected = activeChannel();
  if (selected != nullptr && activeDigitIndex_ >= selected->digitsCount()) {
    activeDigitIndex_ = static_cast<uint8_t>(selected->digitsCount() - 1U);
  }
}

void MultiDacController::selectNextDigit() {
  const DacChannel *selected = activeChannel();
  if (selected == nullptr) {
    return;
  }
  activeDigitIndex_ = static_cast<uint8_t>(
      (activeDigitIndex_ + 1U) % static_cast<uint8_t>(selected->digitsCount()));
}

void MultiDacController::selectPreviousDigit() {
  const DacChannel *selected = activeChannel();
  if (selected == nullptr) {
    return;
  }
  const uint8_t digits = selected->digitsCount();
  activeDigitIndex_ =
      (activeDigitIndex_ == 0) ? static_cast<uint8_t>(digits - 1U)
                               : static_cast<uint8_t>(activeDigitIndex_ - 1U);
}

bool MultiDacController::adjustActiveByDigitSteps(int8_t steps) {
  DacChannel *selected = activeChannel();
  if (selected == nullptr) {
    return false;
  }
  return selected->adjustByDigit(activeDigitIndex_, steps);
}

uint16_t MultiDacController::pow10(uint8_t exponent) {
  uint16_t result = 1;
  for (uint8_t i = 0; i < exponent; ++i) {
    result = static_cast<uint16_t>(result * 10U);
  }
  return result;
}

}  // namespace dac
