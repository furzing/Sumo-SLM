#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include "../../include/xumo_types.hpp"

namespace xumo {

class LineCalibration {
 public:
  void begin();
  void captureBlack();
  void captureWhite();
  void print(Stream& out) const;
  EdgeState classify(const SensorFrame& frame);

 private:
  void capture(bool black);
  bool updateWhite(uint8_t index, uint16_t raw);
  uint8_t pinFor(uint8_t index) const;

  Preferences preferences_;
  uint16_t black_[4]{};
  uint16_t white_[4]{};
  bool onWhite_[4]{};
};

} // namespace xumo
