#include "situation_estimator.hpp"

#include <math.h>
#include "../../include/xumo_config.hpp"

namespace xumo {

OpponentSector SituationEstimator::estimateOpponent(const SensorFrame& f, uint32_t nowMs) {
  OpponentSector sector = OpponentSector::None;
  if (f.irFrontLeft && f.irFrontRight) sector = OpponentSector::Front;
  else if (f.irFrontLeft && f.irLeft) sector = OpponentSector::FrontLeft;
  else if (f.irFrontRight && f.irRight) sector = OpponentSector::FrontRight;
  else if (f.irFrontLeft) sector = OpponentSector::FrontLeft;
  else if (f.irFrontRight) sector = OpponentSector::FrontRight;
  else if (f.irLeft && f.irRight) sector = OpponentSector::Ambiguous;
  else if (f.irLeft) sector = OpponentSector::Left;
  else if (f.irRight) sector = OpponentSector::Right;
  else if (f.tofValid) sector = OpponentSector::Front;

  if (sector != OpponentSector::None) {
    lastOpponent_ = sector;
    lastOpponentMs_ = nowMs;
  }
  return sector;
}

RangeState SituationEstimator::estimateRange(const SensorFrame& f) const {
  if (!f.tofValid) {
    return (f.irFrontLeft || f.irFrontRight || f.irLeft || f.irRight)
               ? RangeState::Near
               : RangeState::Invalid;
  }
  if (f.tofMm <= config::TOF_CONTACT_MM) return RangeState::Contact;
  if (f.tofMm <= config::TOF_NEAR_MM) return RangeState::Near;
  if (f.tofMm <= config::TOF_CONFIRMED_ATTACK_MM) return RangeState::Mid;
  return RangeState::Far;
}

void SituationEstimator::estimateContact(const SensorFrame& f, Situation& s) {
  const float forwardIntent = (f.commandedLeft + f.commandedRight) * 0.5f;
  const float turnIntent = (f.commandedRight - f.commandedLeft) * 0.5f;
  const float expectedYaw = turnIntent * 720.0f;
  const bool frontOpponent = s.opponent == OpponentSector::Front ||
                             s.opponent == OpponentSector::FrontLeft ||
                             s.opponent == OpponentSector::FrontRight;
  const bool close = s.range == RangeState::Contact || s.range == RangeState::Near;
  const bool unexpectedYaw = fabsf(f.gyroYawDps - expectedYaw) > config::UNEXPECTED_YAW_DPS;
  const bool rearEdge = s.edge == EdgeState::RearLeft || s.edge == EdgeState::RearRight ||
                        s.edge == EdgeState::RearBoth;

  if (frontOpponent && close && forwardIntent > 0.60f) {
    if (f.accelForwardG < -config::PUSH_ACCEL_G) losingPushScore_ += 4;
    else if (unexpectedYaw) losingPushScore_ += 2;
    else if (losingPushScore_ > 0) --losingPushScore_;
    if (rearEdge) losingPushScore_ = 100;
  } else if (losingPushScore_ > 1) {
    losingPushScore_ -= 2;
  } else {
    losingPushScore_ = 0;
  }

  if (losingPushScore_ >= 18) {
    s.contact = ContactState::LosingPush;
    s.push = PushDirection::Backward;
    return;
  }

  if (f.irRight && f.accelLeftG > config::PUSH_ACCEL_G && unexpectedYaw) {
    s.contact = ContactState::SidePush;
    s.push = PushDirection::Left;
    return;
  }
  if (f.irLeft && f.accelLeftG < -config::PUSH_ACCEL_G && unexpectedYaw) {
    s.contact = ContactState::SidePush;
    s.push = PushDirection::Right;
    return;
  }

  const float horizontalImpact = hypotf(f.accelForwardG, f.accelLeftG);
  if (horizontalImpact > config::IMPACT_ACCEL_G && s.opponent != OpponentSector::None) {
    s.contact = ContactState::Impact;
    return;
  }

  if (frontOpponent && close && forwardIntent > 0.30f) {
    s.contact = ContactState::Attacking;
    return;
  }

  if (unexpectedYaw && fabsf(f.gyroYawDps) > config::UNEXPECTED_YAW_DPS) {
    s.contact = ContactState::UncontrolledRotation;
    s.push = f.gyroYawDps > 0 ? PushDirection::RotatingLeft : PushDirection::RotatingRight;
  }
}

Situation SituationEstimator::update(const SensorFrame& frame) {
  Situation result;
  const uint32_t nowMs = static_cast<uint32_t>(frame.timestampUs / 1000ULL);
  result.edge = lines_.classify(frame);
  result.opponent = estimateOpponent(frame, nowMs);
  result.range = estimateRange(frame);
  if (result.opponent == OpponentSector::None && nowMs - lastOpponentMs_ <= config::OPPONENT_MEMORY_MS) {
    result.opponentRemembered = true;
  }
  estimateContact(frame, result);
  return result;
}

} // namespace xumo
