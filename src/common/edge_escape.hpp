#pragma once

#include "../../include/xumo_types.hpp"

namespace xumo {

class EdgeEscape {
 public:
  bool update(const Situation& situation, uint32_t nowMs, MotorCommand& output);
  void reset();

 private:
  void start(EdgeState edge, OpponentSector opponent, uint32_t nowMs);

  bool active_ = false;
  bool primary_ = false;
  uint32_t phaseUntilMs_ = 0;
  MotorCommand primaryCommand_{};
  MotorCommand recoveryCommand_{};
};

} // namespace xumo
