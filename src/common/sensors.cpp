#include "sensors.hpp"

#include <math.h>
#include <esp_timer.h>
#include "../../include/xumo_config.hpp"

namespace xumo {

bool Sensors::begin() {
  analogReadResolution(12);
  analogSetPinAttenuation(config::PIN_LINE_FRONT_LEFT, ADC_11db);
  analogSetPinAttenuation(config::PIN_LINE_FRONT_RIGHT, ADC_11db);
  analogSetPinAttenuation(config::PIN_LINE_REAR_LEFT, ADC_11db);
  analogSetPinAttenuation(config::PIN_LINE_REAR_RIGHT, ADC_11db);

  pinMode(config::PIN_IR_FRONT_LEFT, INPUT_PULLUP);
  pinMode(config::PIN_IR_FRONT_RIGHT, INPUT_PULLUP);
  pinMode(config::PIN_IR_LEFT, INPUT_PULLUP);
  pinMode(config::PIN_IR_RIGHT, INPUT_PULLUP);
  pinMode(config::PIN_IMU_INT, INPUT);

  imuReady_ = beginImu();
  tofReady_ = beginTof();
  return imuReady_ && tofReady_;
}

bool Sensors::beginImu() {
  imuWire_.begin(config::PIN_IMU_SDA, config::PIN_IMU_SCL, config::IMU_I2C_HZ);

  // First try AD0 low (0x68), then AD0 high (0x69).
  ICM_20948_Status_e status = imu_.begin(imuWire_, false);
  if (status != ICM_20948_Stat_Ok) status = imu_.begin(imuWire_, true);
  if (status != ICM_20948_Stat_Ok) return false;

  calibrateImuBias();
  return true;
}

void Sensors::calibrateImuBias() {
  constexpr uint16_t wanted = 300;
  uint16_t captured = 0;
  double sumAx = 0.0, sumAy = 0.0;
  double sumGx = 0.0, sumGy = 0.0, sumGz = 0.0;
  const uint32_t deadline = millis() + 4000;

  while (captured < wanted && static_cast<int32_t>(deadline - millis()) > 0) {
    if (!imu_.dataReady()) {
      delay(2);
      continue;
    }
    imu_.getAGMT();
    sumAx += imu_.accX() / 1000.0f;
    sumAy += imu_.accY() / 1000.0f;
    sumGx += imu_.gyrX();
    sumGy += imu_.gyrY();
    sumGz += imu_.gyrZ();
    ++captured;
  }

  if (captured > 50) {
    accelBiasX_ = sumAx / captured;
    accelBiasY_ = sumAy / captured;
    gyroBiasX_ = sumGx / captured;
    gyroBiasY_ = sumGy / captured;
    gyroBiasZ_ = sumGz / captured;
  }
}

bool Sensors::beginTof() {
  pinMode(config::PIN_TOF_XSHUT, OUTPUT);
  digitalWrite(config::PIN_TOF_XSHUT, LOW);
  delay(5);
  digitalWrite(config::PIN_TOF_XSHUT, HIGH);
  delay(5);

  tofWire_.begin(config::PIN_TOF_SDA, config::PIN_TOF_SCL, config::TOF_I2C_HZ);
  tof_.setBus(&tofWire_);
  tof_.setTimeout(35);
  if (!tof_.init()) return false;
  tof_.setMeasurementTimingBudget(config::TOF_TIMING_BUDGET_US);
  tof_.startContinuous(config::TOF_PERIOD_MS);
  return true;
}

void Sensors::pollImu() {
  if (!imuReady_ || !imu_.dataReady()) return;
  imu_.getAGMT();

  ImuCache next;
  next.ax = imu_.accX() / 1000.0f - accelBiasX_;
  next.ay = imu_.accY() / 1000.0f - accelBiasY_;
  next.az = imu_.accZ() / 1000.0f;
  next.gx = imu_.gyrX() - gyroBiasX_;
  next.gy = imu_.gyrY() - gyroBiasY_;
  next.gz = imu_.gyrZ() - gyroBiasZ_;

  portENTER_CRITICAL(&cacheMux_);
  constexpr float alpha = 0.32f;
  imuCache_.ax += alpha * (next.ax - imuCache_.ax);
  imuCache_.ay += alpha * (next.ay - imuCache_.ay);
  imuCache_.az += alpha * (next.az - imuCache_.az);
  imuCache_.gx += alpha * (next.gx - imuCache_.gx);
  imuCache_.gy += alpha * (next.gy - imuCache_.gy);
  imuCache_.gz += alpha * (next.gz - imuCache_.gz);
  portEXIT_CRITICAL(&cacheMux_);
}

void Sensors::pollTof() {
  if (!tofReady_) return;
  const uint16_t value = tof_.readRangeContinuousMillimeters();
  const bool valid = !tof_.timeoutOccurred() && value > 15 && value <= config::TOF_HARD_MAX_MM;
  portENTER_CRITICAL(&cacheMux_);
  tofMm_ = value;
  tofValid_ = valid;
  tofUpdatedMs_ = millis();
  portEXIT_CRITICAL(&cacheMux_);
}

SensorFrame Sensors::snapshot(float commandedLeft, float commandedRight) {
  SensorFrame frame;
  frame.timestampUs = esp_timer_get_time();
  frame.lineFrontLeft = analogRead(config::PIN_LINE_FRONT_LEFT);
  frame.lineFrontRight = analogRead(config::PIN_LINE_FRONT_RIGHT);
  frame.lineRearLeft = analogRead(config::PIN_LINE_REAR_LEFT);
  frame.lineRearRight = analogRead(config::PIN_LINE_REAR_RIGHT);

  frame.irFrontLeft = digitalRead(config::PIN_IR_FRONT_LEFT) == config::IR_DETECTED_LEVEL;
  frame.irFrontRight = digitalRead(config::PIN_IR_FRONT_RIGHT) == config::IR_DETECTED_LEVEL;
  frame.irLeft = digitalRead(config::PIN_IR_LEFT) == config::IR_DETECTED_LEVEL;
  frame.irRight = digitalRead(config::PIN_IR_RIGHT) == config::IR_DETECTED_LEVEL;

  portENTER_CRITICAL(&cacheMux_);
  const ImuCache imu = imuCache_;
  frame.tofMm = tofMm_;
  frame.tofValid = tofValid_;
  const uint32_t updated = tofUpdatedMs_;
  portEXIT_CRITICAL(&cacheMux_);

  frame.tofAgeMs = updated == 0 ? UINT32_MAX : millis() - updated;
  if (frame.tofAgeMs > config::TOF_STALE_MS) frame.tofValid = false;

  frame.accelForwardG = imu.ax;
  frame.accelLeftG = imu.ay;
  frame.accelUpG = imu.az;
  frame.gyroRollDps = imu.gx;
  frame.gyroPitchDps = imu.gy;
  frame.gyroYawDps = imu.gz;
  frame.commandedLeft = commandedLeft;
  frame.commandedRight = commandedRight;
  return frame;
}

} // namespace xumo
