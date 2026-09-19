#include "policy.hpp"

#include "../../include/xumo_config.hpp"

namespace xumo {

MotorCommand RulesPolicy::startBreakContact(const Situation& s, uint32_t nowMs) {
  if (s.opponent == OpponentSector::Right || s.opponent == OpponentSector::FrontRight ||
      s.push == PushDirection::Left) {
    breakLeft_ = true; // Opponent on right: pivot/escape left.
  } else if (s.opponent == OpponentSector::Left || s.opponent == OpponentSector::FrontLeft ||
             s.push == PushDirection::Right) {
    breakLeft_ = false;
  } else {
    breakLeft_ = !breakLeft_; // Do not become predictable in symmetric head-on contact.
  }
  breakUntilMs_ = nowMs + config::BREAK_CONTACT_MS;
  return breakLeft_ ? MotorCommand{-0.30f, 0.95f, ActionId::BreakContactLeft, true}
                    : MotorCommand{0.95f, -0.30f, ActionId::BreakContactRight, true};
}

MotorCommand RulesPolicy::decide(const SensorFrame& frame, const Situation& s) {
  const uint32_t nowMs = static_cast<uint32_t>(frame.timestampUs / 1000ULL);
  if (static_cast<int32_t>(breakUntilMs_ - nowMs) > 0) {
    return breakLeft_ ? MotorCommand{-0.30f, 0.95f, ActionId::BreakContactLeft, true}
                      : MotorCommand{0.95f, -0.30f, ActionId::BreakContactRight, true};
  }

  if (s.contact == ContactState::LosingPush || s.contact == ContactState::SidePush) {
    return startBreakContact(s, nowMs);
  }

  switch (s.opponent) {
    case OpponentSector::Front:
      if (s.range == RangeState::Far) {
        // A 0.8-1.45 m single-zone ToF return could be a person outside the ring.
        // Verify by approaching cautiously; never convert it directly to a charge.
        return {config::FAR_APPROACH_SPEED, config::FAR_APPROACH_SPEED,
                ActionId::AttackStraight, false};
      }
      if (!frame.irFrontLeft && !frame.irFrontRight && s.range == RangeState::Mid) {
        return {0.72f, 0.72f, ActionId::AttackStraight, false};
      }
      return {config::ATTACK_SPEED, config::ATTACK_SPEED, ActionId::AttackStraight, false};
    case OpponentSector::FrontLeft:
      searchLeft_ = true;
      return {config::TRACK_SLOW, config::TRACK_FAST, ActionId::AttackCurveLeft, false};
    case OpponentSector::FrontRight:
      searchLeft_ = false;
      return {config::TRACK_FAST, config::TRACK_SLOW, ActionId::AttackCurveRight, false};
    case OpponentSector::Left:
      searchLeft_ = true;
      return {-config::SEARCH_SPEED, config::SEARCH_SPEED, ActionId::TrackLeft, false};
    case OpponentSector::Right:
      searchLeft_ = false;
      return {config::SEARCH_SPEED, -config::SEARCH_SPEED, ActionId::TrackRight, false};
    case OpponentSector::Ambiguous:
      return {0.35f, 0.35f, ActionId::AttackStraight, false};
    case OpponentSector::None:
      break;
  }

  if (frame.tofValid && frame.tofMm <= config::TOF_HARD_MAX_MM) {
    // ToF alone at long range is only a candidate. Approach cautiously until IR confirms.
    return {config::FAR_APPROACH_SPEED, config::FAR_APPROACH_SPEED,
            ActionId::AttackStraight, false};
  }

  if (searchLeft_) {
    return {-config::SEARCH_SPEED, config::SEARCH_SPEED, ActionId::SearchLeft, false};
  }
  return {config::SEARCH_SPEED, -config::SEARCH_SPEED, ActionId::SearchRight, false};
}

bool AiPolicy::infer(const SensorFrame&, const Situation&, MotorCommand&) {
  // Integration point for the future quantized temporal model. Returning false is
  // intentional: unvalidated model output must never command a competition robot.
  return false;
}

MotorCommand AiPolicy::decide(const SensorFrame& frame, const Situation& situation) {
  MotorCommand output;
  if (modelReady_ && infer(frame, situation, output)) return output;
  return fallback_.decide(frame, situation);
}

} // namespace xumo
