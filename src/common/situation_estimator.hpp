#pragma once

#include <Arduino.h>
#include "line_calibration.hpp"
#include "../../include/xumo_types.hpp"

namespace xumo {

class SituationEstimator {
 public:
  explicit SituationEstimator(LineCalibration& lines) : lines_(lines) {}
  Situation update(const SensorFrame& frame);

 private:
  OpponentSector estimateOpponent(const SensorFrame& frame, uint32_t nowMs);
  RangeState estimateRange(const SensorFrame& frame) const;
  void estimateContact(const SensorFrame& frame, Situation& situation);

  LineCalibration& lines_;
  OpponentSector lastOpponent_ = OpponentSector::None;
  uint32_t lastOpponentMs_ = 0;
  uint16_t losingPushScore_ = 0;
};

} // namespace xumo
