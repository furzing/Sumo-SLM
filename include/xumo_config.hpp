#pragma once

#include <Arduino.h>

namespace xumo::config {

// ESP32-S3-WROOM-1-N16R8: GPIO35-37 are occupied by octal PSRAM.
// GPIO19/20 are deliberately reserved for native USB.
// GPIO0/3/45/46 are deliberately avoided because they are strapping pins.

// Four ML1 analog line sensors, powered from 3.3 V.
constexpr uint8_t PIN_LINE_FRONT_LEFT  = 1;  // ADC1_CH0
constexpr uint8_t PIN_LINE_FRONT_RIGHT = 2;  // ADC1_CH1
constexpr uint8_t PIN_LINE_REAR_LEFT   = 4;  // ADC1_CH3
constexpr uint8_t PIN_LINE_REAR_RIGHT  = 5;  // ADC1_CH4

// ICM-20948 on its own 400 kHz I2C bus. On the pictured breakout: SCLK is
// I2C SCL, SDI is I2C SDA, NCS is hard-wired to 3.3 V, and AD0 is GND (0x68).
// Mount chip X forward, Y left, Z up.
constexpr uint8_t PIN_IMU_SDA = 8;
constexpr uint8_t PIN_IMU_SCL = 9;
constexpr uint8_t PIN_IMU_INT = 6; // Reserved; polling is used initially.

// GY-53: connect PS to GND for direct VL53L0X I2C mode.
constexpr uint8_t PIN_TOF_SDA   = 21;
constexpr uint8_t PIN_TOF_SCL   = 18;
constexpr uint8_t PIN_TOF_XSHUT = 7;

// JS40F digital opponent sensors, powered from 3.3 V.
constexpr uint8_t PIN_IR_FRONT_LEFT  = 10;
constexpr uint8_t PIN_IR_FRONT_RIGHT = 11;
constexpr uint8_t PIN_IR_LEFT        = 12;
constexpr uint8_t PIN_IR_RIGHT       = 13;
constexpr uint8_t IR_DETECTED_LEVEL  = LOW; // Flip to HIGH if bench test shows inversion.

// IFX007T H-bridge controls. INA/INB are PWM-capable logic inputs.
constexpr uint8_t PIN_MOTOR_LEFT_IN_A  = 14;
constexpr uint8_t PIN_MOTOR_LEFT_IN_B  = 15;
constexpr uint8_t PIN_MOTOR_RIGHT_IN_A = 16;
constexpr uint8_t PIN_MOTOR_RIGHT_IN_B = 17;

// Separate INH/EN lines cover boards exposing four half-bridge enables.
constexpr uint8_t PIN_MOTOR_LEFT_EN_A  = 38;
constexpr uint8_t PIN_MOTOR_LEFT_EN_B  = 39;
constexpr uint8_t PIN_MOTOR_RIGHT_EN_A = 40;
constexpr uint8_t PIN_MOTOR_RIGHT_EN_B = 41;

// Fail-safe run input: open/disconnected means STOP; pull to GND means RUN.
constexpr uint8_t PIN_RUN_ENABLE = 42;
constexpr bool RUN_ENABLE_ACTIVE_LOW = true;

// XMotion Mega motor-controller link. Used only by the xmotion firmware build.
// ESP TX needs a proper 3.3V-to-5V UART level shifter before XMotion D0/RX.
// Keep the XMotion TX/D1 line disconnected unless it is shifted down to 3.3 V.
constexpr uint8_t PIN_XMOTION_UART_TX = 43;
constexpr uint8_t PIN_XMOTION_UART_RX = 44;
constexpr uint32_t XMOTION_UART_BAUD = 115200;
constexpr uint32_t XMOTION_PACKET_PERIOD_US = 4000; // 250 Hz binary commands

// Change these after the first wheels-off-the-ground direction test.
constexpr bool LEFT_MOTOR_INVERTED  = false;
constexpr bool RIGHT_MOTOR_INVERTED = true;

constexpr uint32_t SERIAL_BAUD = 115200;
constexpr uint32_t IMU_I2C_HZ = 400000;
constexpr uint32_t TOF_I2C_HZ = 400000;
constexpr uint32_t MOTOR_PWM_HZ = 20000;
constexpr uint8_t MOTOR_PWM_BITS = 10;

constexpr uint32_t CONTROL_PERIOD_US = 1000; // 1 kHz edge/motor loop
constexpr uint32_t IMU_PERIOD_US = 4000;     // 250 Hz
constexpr uint32_t TOF_PERIOD_MS = 25;       // ~40 Hz around a 20 ms budget
constexpr uint32_t LOG_PERIOD_MS = 20;       // 50 Hz CSV during development
// Most sumo rules require a five-second delay after the start switch. Confirm
// your event rulebook, then change only this value if its requirement differs.
constexpr uint32_t MATCH_START_DELAY_MS = 5000;

constexpr uint16_t TOF_TIMING_BUDGET_US = 20000;
constexpr uint16_t TOF_HARD_MAX_MM = 1450;
constexpr uint16_t TOF_CONFIRMED_ATTACK_MM = 800;
constexpr uint16_t TOF_NEAR_MM = 250;
constexpr uint16_t TOF_CONTACT_MM = 130;
constexpr uint32_t TOF_STALE_MS = 100;

// Conservative defaults. Replace through the B/W serial calibration commands.
constexpr uint16_t DEFAULT_LINE_BLACK = 3000;
constexpr uint16_t DEFAULT_LINE_WHITE = 500;

constexpr float ATTACK_SPEED = 1.0f;
constexpr float TRACK_FAST = 0.82f;
constexpr float TRACK_SLOW = 0.30f;
constexpr float SEARCH_SPEED = 0.56f;
constexpr float FAR_APPROACH_SPEED = 0.42f;

constexpr uint32_t EDGE_PRIMARY_MS = 170;
constexpr uint32_t EDGE_RECOVERY_MS = 120;
constexpr uint32_t BREAK_CONTACT_MS = 180;
constexpr uint32_t OPPONENT_MEMORY_MS = 120;

constexpr float IMPACT_ACCEL_G = 0.32f;
constexpr float PUSH_ACCEL_G = 0.18f;
constexpr float UNEXPECTED_YAW_DPS = 180.0f;

} // namespace xumo::config
