#include "motor_driver.hpp"

#include <math.h>
#include "../../include/xumo_config.hpp"

namespace xumo {

namespace {
#if defined(XUMO_XMOTION_BUILD)
HardwareSerial xmotionUart(1);
#else
constexpr uint8_t PWM_LEFT_A = 0;
constexpr uint8_t PWM_LEFT_B = 1;
constexpr uint8_t PWM_RIGHT_A = 2;
constexpr uint8_t PWM_RIGHT_B = 3;
constexpr uint16_t PWM_MAX = (1u << config::MOTOR_PWM_BITS) - 1u;
#endif
}

void MotorDriver::begin() {
#if defined(XUMO_XMOTION_BUILD)
  xmotionUart.begin(config::XMOTION_UART_BAUD, SERIAL_8N1,
                    config::PIN_XMOTION_UART_RX, config::PIN_XMOTION_UART_TX);
  arm(false);
  stopImmediate();
#else
  pinMode(config::PIN_MOTOR_LEFT_EN_A, OUTPUT);
  pinMode(config::PIN_MOTOR_LEFT_EN_B, OUTPUT);
  pinMode(config::PIN_MOTOR_RIGHT_EN_A, OUTPUT);
  pinMode(config::PIN_MOTOR_RIGHT_EN_B, OUTPUT);

  ledcSetup(PWM_LEFT_A, config::MOTOR_PWM_HZ, config::MOTOR_PWM_BITS);
  ledcSetup(PWM_LEFT_B, config::MOTOR_PWM_HZ, config::MOTOR_PWM_BITS);
  ledcSetup(PWM_RIGHT_A, config::MOTOR_PWM_HZ, config::MOTOR_PWM_BITS);
  ledcSetup(PWM_RIGHT_B, config::MOTOR_PWM_HZ, config::MOTOR_PWM_BITS);
  ledcAttachPin(config::PIN_MOTOR_LEFT_IN_A, PWM_LEFT_A);
  ledcAttachPin(config::PIN_MOTOR_LEFT_IN_B, PWM_LEFT_B);
  ledcAttachPin(config::PIN_MOTOR_RIGHT_IN_A, PWM_RIGHT_A);
  ledcAttachPin(config::PIN_MOTOR_RIGHT_IN_B, PWM_RIGHT_B);
  arm(false);
  stopImmediate();
#endif
}

void MotorDriver::arm(bool enabled) {
  armed_ = enabled;
#if defined(XUMO_XMOTION_BUILD)
  sendXMotionPacket(0, 0, true);
  if (!enabled) stopImmediate();
#else
  const uint8_t level = enabled ? HIGH : LOW;
  digitalWrite(config::PIN_MOTOR_LEFT_EN_A, level);
  digitalWrite(config::PIN_MOTOR_LEFT_EN_B, level);
  digitalWrite(config::PIN_MOTOR_RIGHT_EN_A, level);
  digitalWrite(config::PIN_MOTOR_RIGHT_EN_B, level);
  if (!enabled) stopImmediate();
#endif
}

void MotorDriver::command(const MotorCommand& command) {
  targetLeft_ = constrain(command.left, -1.0f, 1.0f);
  targetRight_ = constrain(command.right, -1.0f, 1.0f);
  immediate_ = command.immediate;
}

float MotorDriver::approach(float current, float target, float step) {
  if (current < target) return min(current + step, target);
  if (current > target) return max(current - step, target);
  return current;
}

void MotorDriver::update() {
  if (!armed_) {
    stopImmediate();
    return;
  }

  // Normal attack reaches full power in about 50 ms. Emergency edge reversal
  // reaches its requested value in about 13 ms while still limiting current shock.
  const float step = immediate_ ? 0.08f : 0.02f;
  appliedLeft_ = approach(appliedLeft_, targetLeft_, step);
  appliedRight_ = approach(appliedRight_, targetRight_, step);
#if defined(XUMO_XMOTION_BUILD)
  sendXMotionPacket(static_cast<int16_t>(appliedLeft_ * 1000.0f),
                     static_cast<int16_t>(appliedRight_ * 1000.0f), false);
#else
  writeMotor(PWM_LEFT_A, PWM_LEFT_B, appliedLeft_, config::LEFT_MOTOR_INVERTED);
  writeMotor(PWM_RIGHT_A, PWM_RIGHT_B, appliedRight_, config::RIGHT_MOTOR_INVERTED);
#endif
}

#if defined(XUMO_XMOTION_BUILD)
void MotorDriver::sendXMotionPacket(int16_t left, int16_t right, bool force) {
  const uint32_t nowUs = micros();
  if (!force && nowUs - lastXMotionPacketUs_ < config::XMOTION_PACKET_PERIOD_US) return;
  lastXMotionPacketUs_ = nowUs;

  // Packet: A5, left-low, left-high, right-low, right-high, XOR checksum.
  const uint8_t packet[6] = {
      0xA5,
      static_cast<uint8_t>(left & 0xFF), static_cast<uint8_t>((left >> 8) & 0xFF),
      static_cast<uint8_t>(right & 0xFF), static_cast<uint8_t>((right >> 8) & 0xFF),
      static_cast<uint8_t>(0xA5 ^ (left & 0xFF) ^ ((left >> 8) & 0xFF) ^
                           (right & 0xFF) ^ ((right >> 8) & 0xFF)),
  };
  xmotionUart.write(packet, sizeof(packet));
}
#else
void MotorDriver::writeMotor(uint8_t channelA, uint8_t channelB, float value, bool inverted) {
  if (inverted) value = -value;
  const uint16_t duty = static_cast<uint16_t>(fabsf(value) * PWM_MAX);
  if (value > 0.001f) {
    ledcWrite(channelA, duty);
    ledcWrite(channelB, 0);
  } else if (value < -0.001f) {
    ledcWrite(channelA, 0);
    ledcWrite(channelB, duty);
  } else {
    // Both low is coast. It is the safest default across unknown IFX007T boards.
    ledcWrite(channelA, 0);
    ledcWrite(channelB, 0);
  }
}
#endif

void MotorDriver::stopImmediate() {
  targetLeft_ = targetRight_ = 0.0f;
  appliedLeft_ = appliedRight_ = 0.0f;
#if defined(XUMO_XMOTION_BUILD)
  sendXMotionPacket(0, 0, true);
#else
  ledcWrite(PWM_LEFT_A, 0);
  ledcWrite(PWM_LEFT_B, 0);
  ledcWrite(PWM_RIGHT_A, 0);
  ledcWrite(PWM_RIGHT_B, 0);
#endif
}

} // namespace xumo
