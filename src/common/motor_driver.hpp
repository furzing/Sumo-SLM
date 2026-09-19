#pragma once

#include <Arduino.h>
#include "../../include/xumo_types.hpp"

namespace xumo {

class MotorDriver {
 public:
  void begin();
  void arm(bool enabled);
  void command(const MotorCommand& command);
  void update();
  void stopImmediate();

  float appliedLeft() const { return appliedLeft_; }
  float appliedRight() const { return appliedRight_; }

 private:
#if defined(XUMO_XMOTION_BUILD)
  void sendXMotionPacket(int16_t left, int16_t right, bool force);
  uint32_t lastXMotionPacketUs_ = 0;
#else
  void writeMotor(uint8_t channelA, uint8_t channelB, float value, bool inverted);
#endif
  static float approach(float current, float target, float step);

  bool armed_ = false;
  bool immediate_ = false;
  float targetLeft_ = 0.0f;
  float targetRight_ = 0.0f;
  float appliedLeft_ = 0.0f;
  float appliedRight_ = 0.0f;
};

} // namespace xumo
