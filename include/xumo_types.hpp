#pragma once

#include <Arduino.h>

namespace xumo {

enum class EdgeState : uint8_t {
  Clear,
  FrontLeft,
  FrontRight,
  FrontBoth,
  RearLeft,
  RearRight,
  RearBoth,
  Multiple
};

enum class OpponentSector : uint8_t {
  None,
  Front,
  FrontLeft,
  FrontRight,
  Left,
  Right,
  Ambiguous
};

enum class RangeState : uint8_t { Invalid, Contact, Near, Mid, Far };

enum class ContactState : uint8_t {
  NoContact,
  Impact,
  Attacking,
  LosingPush,
  SidePush,
  UncontrolledRotation
};

enum class PushDirection : uint8_t {
  None,
  Backward,
  Left,
  Right,
  RotatingLeft,
  RotatingRight
};

enum class ActionId : uint8_t {
  Stop,
  SearchLeft,
  SearchRight,
  TrackLeft,
  TrackRight,
  AttackStraight,
  AttackCurveLeft,
  AttackCurveRight,
  BreakContactLeft,
  BreakContactRight,
  EdgeEscape,
  Recover
};

struct SensorFrame {
  uint64_t timestampUs = 0;
  uint16_t lineFrontLeft = 0;
  uint16_t lineFrontRight = 0;
  uint16_t lineRearLeft = 0;
  uint16_t lineRearRight = 0;

  bool irFrontLeft = false;
  bool irFrontRight = false;
  bool irLeft = false;
  bool irRight = false;

  uint16_t tofMm = 0;
  bool tofValid = false;
  uint32_t tofAgeMs = UINT32_MAX;

  float accelForwardG = 0.0f;
  float accelLeftG = 0.0f;
  float accelUpG = 0.0f;
  float gyroRollDps = 0.0f;
  float gyroPitchDps = 0.0f;
  float gyroYawDps = 0.0f;

  float commandedLeft = 0.0f;
  float commandedRight = 0.0f;
};

struct Situation {
  EdgeState edge = EdgeState::Clear;
  OpponentSector opponent = OpponentSector::None;
  RangeState range = RangeState::Invalid;
  ContactState contact = ContactState::NoContact;
  PushDirection push = PushDirection::None;
  bool opponentRemembered = false;
};

struct MotorCommand {
  float left = 0.0f;
  float right = 0.0f;
  ActionId action = ActionId::Stop;
  bool immediate = false;

  constexpr MotorCommand() = default;
  constexpr MotorCommand(float leftValue, float rightValue, ActionId actionValue, bool immediateValue)
      : left(leftValue), right(rightValue), action(actionValue), immediate(immediateValue) {}
};

} // namespace xumo
