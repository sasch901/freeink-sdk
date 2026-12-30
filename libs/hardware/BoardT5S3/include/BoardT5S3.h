#pragma once

#include <Arduino.h>

#include "BoardT5S3Pins.h"

namespace BoardT5S3 {

class ScopedI2CLock {
 public:
  ScopedI2CLock();
  ~ScopedI2CLock();

  ScopedI2CLock(const ScopedI2CLock&) = delete;
  ScopedI2CLock& operator=(const ScopedI2CLock&) = delete;

 private:
  bool locked_ = false;
};

void begin();
void beginI2C();
void prepareSdBus();
void disableGpsLora();
// Switches the panel supply and the radios off and reads the result back. The
// PCA9535 keeps its outputs through deep sleep, so a rail left on stays on.
bool prepareForDeepSleep();
bool pca9535Present();
bool readPca9535Pin(uint8_t pin, bool* high);
bool writePca9535Pin(uint8_t pin, bool high);
bool setPca9535PinMode(uint8_t pin, uint8_t mode);
bool readButton();

}  // namespace BoardT5S3
