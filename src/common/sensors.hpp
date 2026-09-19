#pragma once

#include <Arduino.h>
#include <ICM_20948.h>
#include <VL53L0X.h>
#include <Wire.h>
#include "../../include/xumo_types.hpp"

namespace xumo {

class Sensors {
 public:
  bool begin();
  void pollImu();
  void pollTof();
  SensorFrame snapshot(float commandedLeft, float commandedRight);

  bool imuReady() const { return imuReady_; }
  bool tofReady() const { return tofReady_; }

 private:
  struct ImuCache {
    float ax = 0.0f;
    float ay = 0.0f;
    float az = 0.0f;
    float gx = 0.0f;
    float gy = 0.0f;
    float gz = 0.0f;
  };

  bool beginImu();
  bool beginTof();
  void calibrateImuBias();

  TwoWire imuWire_{0};
  TwoWire tofWire_{1};
  ICM_20948_I2C imu_;
  VL53L0X tof_;
  bool imuReady_ = false;
  bool tofReady_ = false;

  float accelBiasX_ = 0.0f;
  float accelBiasY_ = 0.0f;
  float gyroBiasX_ = 0.0f;
  float gyroBiasY_ = 0.0f;
  float gyroBiasZ_ = 0.0f;

  portMUX_TYPE cacheMux_ = portMUX_INITIALIZER_UNLOCKED;
  ImuCache imuCache_{};
  uint16_t tofMm_ = 0;
  bool tofValid_ = false;
  uint32_t tofUpdatedMs_ = 0;
};

} // namespace xumo
