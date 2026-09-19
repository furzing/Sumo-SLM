#include "edge_escape.hpp"

#include "../../include/xumo_config.hpp"

namespace xumo {

void EdgeEscape::start(EdgeState edge, OpponentSector opponent, uint32_t nowMs) {
  active_ = true;
  primary_ = true;
  phaseUntilMs_ = nowMs + config::EDGE_PRIMARY_MS;

  switch (edge) {
    case EdgeState::FrontLeft:
      primaryCommand_ = {-0.55f, -1.0f, ActionId::EdgeEscape, true};
      recoveryCommand_ = {0.65f, -0.65f, ActionId::Recover, true};
      break;
    case EdgeState::FrontRight:
      primaryCommand_ = {-1.0f, -0.55f, ActionId::EdgeEscape, true};
      recoveryCommand_ = {-0.65f, 0.65f, ActionId::Recover, true};
      break;
    case EdgeState::RearLeft:
      primaryCommand_ = {1.0f, 0.50f, ActionId::EdgeEscape, true};
      recoveryCommand_ = {0.65f, -0.65f, ActionId::Recover, true};
      break;
    case EdgeState::RearRight:
      primaryCommand_ = {0.50f, 1.0f, ActionId::EdgeEscape, true};
      recoveryCommand_ = {-0.65f, 0.65f, ActionId::Recover, true};
      break;
    case EdgeState::RearBoth:
      if (opponent == OpponentSector::Right || opponent == OpponentSector::FrontRight) {
        primaryCommand_ = {0.35f, 1.0f, ActionId::EdgeEscape, true};
        recoveryCommand_ = {-0.55f, 0.70f, ActionId::Recover, true};
      } else {
        primaryCommand_ = {1.0f, 0.35f, ActionId::EdgeEscape, true};
        recoveryCommand_ = {0.70f, -0.55f, ActionId::Recover, true};
      }
      break;
    case EdgeState::FrontBoth:
    case EdgeState::Multiple:
      primaryCommand_ = {-1.0f, -1.0f, ActionId::EdgeEscape, true};
      recoveryCommand_ = opponent == OpponentSector::Left
                             ? MotorCommand{0.65f, -0.65f, ActionId::Recover, true}
                             : MotorCommand{-0.65f, 0.65f, ActionId::Recover, true};
      break;
    case EdgeState::Clear:
      reset();
      break;
  }
}

bool EdgeEscape::update(const Situation& situation, uint32_t nowMs, MotorCommand& output) {
  if (!active_ && situation.edge != EdgeState::Clear) start(situation.edge, situation.opponent, nowMs);
  if (!active_) return false;

  if (static_cast<int32_t>(phaseUntilMs_ - nowMs) > 0) {
    output = primary_ ? primaryCommand_ : recoveryCommand_;
    return true;
  }

  if (primary_) {
    primary_ = false;
    phaseUntilMs_ = nowMs + config::EDGE_RECOVERY_MS;
    output = recoveryCommand_;
    return true;
  }

  if (situation.edge != EdgeState::Clear) {
    start(situation.edge, situation.opponent, nowMs);
    output = primaryCommand_;
    return true;
  }

  reset();
  return false;
}

void EdgeEscape::reset() {
  active_ = false;
  primary_ = false;
  phaseUntilMs_ = 0;
}

} // namespace xumo
