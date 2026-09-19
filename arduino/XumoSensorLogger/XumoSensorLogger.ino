/*
  Xumo fixed-length sensor logger for ESP32-S3 N16R8.

  Paste into Arduino IDE as XumoSensorLogger.ino. Install:
    - esp32 by Espressif Systems
    - SparkFun ICM-20948 Arduino Library
    - VL53L0X by Pololu

  It NEVER enables or writes the motor H-bridge. It prints exactly 3,000 CSV
  samples (60 seconds at 50 Hz) after you send R in the serial monitor, then
  stops. Send R again for another session. Keep the robot still at boot while
  the IMU learns its stationary bias.

  GY-53 wiring for this logger: PS=GND, SDA=GPIO21, SCL=GPIO18, XSHUT=GPIO7.
*/

#include <Arduino.h>
#include <Wire.h>
#include <ICM_20948.h>
#include <VL53L0X.h>
#include <esp_timer.h>

constexpr uint8_t LINE_FL = 1, LINE_FR = 2, LINE_RL = 4, LINE_RR = 5;
// Pictured ICM header: SDI->GPIO8, SCLK->GPIO9, NCS must be tied to 3.3 V.
constexpr uint8_t IMU_SDA = 8, IMU_SCL = 9, IMU_INT = 6;
constexpr uint8_t TOF_SDA = 21, TOF_SCL = 18, TOF_XSHUT = 7;
constexpr uint8_t IR_FL = 10, IR_FR = 11, IR_L = 12, IR_R = 13;
constexpr uint8_t IR_DETECTED_LEVEL = LOW; // change to HIGH if bench test proves inversion
constexpr uint16_t TOF_MAX_MM = 1450;
constexpr uint16_t LOG_SAMPLES = 3000;     // 3,000 / 50 Hz = 60 seconds
constexpr uint32_t LOG_PERIOD_MS = 20;

struct ImuSample { float ax, ay, az, gx, gy, gz; };
struct SensorSample {
  uint64_t timestampUs; uint16_t lineFL, lineFR, lineRL, lineRR;
  bool irFL, irFR, irL, irR; uint16_t tofMm; bool tofValid; uint32_t tofAgeMs;
  ImuSample imu;
};

TwoWire imuWire(0), tofWire(1);
ICM_20948_I2C imu;
VL53L0X tof;
portMUX_TYPE dataMux = portMUX_INITIALIZER_UNLOCKED;
ImuSample imuCache{};
uint16_t tofMm = 0; bool tofValid = false; uint32_t tofUpdatedMs = 0;
bool imuOK = false, tofOK = false;
float accelBiasX = 0, accelBiasY = 0, gyroBiasX = 0, gyroBiasY = 0, gyroBiasZ = 0;
bool recording = false; uint16_t sampleNumber = 0; uint32_t nextLogMs = 0;

void calibrateImu() {
  uint16_t n = 0; double ax = 0, ay = 0, gx = 0, gy = 0, gz = 0;
  const uint32_t deadline = millis() + 4000;
  while (n < 300 && (int32_t)(deadline - millis()) > 0) {
    if (!imu.dataReady()) { delay(2); continue; }
    imu.getAGMT(); ax += imu.accX() / 1000.0f; ay += imu.accY() / 1000.0f;
    gx += imu.gyrX(); gy += imu.gyrY(); gz += imu.gyrZ(); ++n;
  }
  if (n > 50) { accelBiasX = ax / n; accelBiasY = ay / n; gyroBiasX = gx / n; gyroBiasY = gy / n; gyroBiasZ = gz / n; }
}

bool startImu() {
  imuWire.begin(IMU_SDA, IMU_SCL, 400000);
  ICM_20948_Status_e status = imu.begin(imuWire, false); // AD0 low / 0x68
  if (status != ICM_20948_Stat_Ok) status = imu.begin(imuWire, true); // AD0 high / 0x69
  if (status != ICM_20948_Stat_Ok) return false;
  calibrateImu(); return true;
}

bool startTof() {
  pinMode(TOF_XSHUT, OUTPUT); digitalWrite(TOF_XSHUT, LOW); delay(5); digitalWrite(TOF_XSHUT, HIGH); delay(5);
  tofWire.begin(TOF_SDA, TOF_SCL, 400000); tof.setBus(&tofWire); tof.setTimeout(35);
  if (!tof.init()) return false;
  tof.setMeasurementTimingBudget(20000); tof.startContinuous(25); return true;
}

void imuTask(void*) {
  TickType_t wake = xTaskGetTickCount();
  while (true) {
    if (imuOK && imu.dataReady()) {
      imu.getAGMT();
      ImuSample next{imu.accX() / 1000.0f - accelBiasX, imu.accY() / 1000.0f - accelBiasY, imu.accZ() / 1000.0f,
                     imu.gyrX() - gyroBiasX, imu.gyrY() - gyroBiasY, imu.gyrZ() - gyroBiasZ};
      portENTER_CRITICAL(&dataMux); constexpr float alpha = .32f;
      imuCache.ax += alpha * (next.ax - imuCache.ax); imuCache.ay += alpha * (next.ay - imuCache.ay); imuCache.az += alpha * (next.az - imuCache.az);
      imuCache.gx += alpha * (next.gx - imuCache.gx); imuCache.gy += alpha * (next.gy - imuCache.gy); imuCache.gz += alpha * (next.gz - imuCache.gz);
      portEXIT_CRITICAL(&dataMux);
    }
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(4));
  }
}

void tofTask(void*) {
  TickType_t wake = xTaskGetTickCount();
  while (true) {
    if (tofOK) {
      const uint16_t range = tof.readRangeContinuousMillimeters();
      const bool valid = !tof.timeoutOccurred() && range > 15 && range <= TOF_MAX_MM;
      portENTER_CRITICAL(&dataMux); tofMm = range; tofValid = valid; tofUpdatedMs = millis(); portEXIT_CRITICAL(&dataMux);
    }
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(25));
  }
}

SensorSample readSensors() {
  SensorSample s{}; s.timestampUs = esp_timer_get_time();
  s.lineFL = analogRead(LINE_FL); s.lineFR = analogRead(LINE_FR); s.lineRL = analogRead(LINE_RL); s.lineRR = analogRead(LINE_RR);
  s.irFL = digitalRead(IR_FL) == IR_DETECTED_LEVEL; s.irFR = digitalRead(IR_FR) == IR_DETECTED_LEVEL;
  s.irL = digitalRead(IR_L) == IR_DETECTED_LEVEL; s.irR = digitalRead(IR_R) == IR_DETECTED_LEVEL;
  portENTER_CRITICAL(&dataMux); s.imu = imuCache; s.tofMm = tofMm; s.tofValid = tofValid; const uint32_t updated = tofUpdatedMs; portEXIT_CRITICAL(&dataMux);
  s.tofAgeMs = updated ? millis() - updated : UINT32_MAX;
  if (s.tofAgeMs > 100) s.tofValid = false;
  return s;
}

void printHeader() {
  Serial.println("sample,t_us,line_fl,line_fr,line_rl,line_rr,ir_fl,ir_fr,ir_l,ir_r,tof_mm,tof_valid,tof_age_ms,accel_fwd_g,accel_left_g,accel_up_g,gyro_roll_dps,gyro_pitch_dps,gyro_yaw_dps");
}

void printSample(uint16_t n, const SensorSample& s) {
  Serial.printf("%u,%llu,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%lu,%.4f,%.4f,%.4f,%.2f,%.2f,%.2f\n",
                n, (unsigned long long)s.timestampUs, s.lineFL, s.lineFR, s.lineRL, s.lineRR,
                s.irFL, s.irFR, s.irL, s.irR, s.tofMm, s.tofValid, (unsigned long)s.tofAgeMs,
                s.imu.ax, s.imu.ay, s.imu.az, s.imu.gx, s.imu.gy, s.imu.gz);
}

void startRecording() {
  sampleNumber = 0; recording = true; nextLogMs = millis();
  Serial.printf("# XUMO_LOG_BEGIN,samples=%u,period_ms=%lu\n", LOG_SAMPLES, (unsigned long)LOG_PERIOD_MS);
  printHeader();
}

void setup() {
  Serial.begin(115200); delay(700); Serial.println("\nXumo sensor logger: keep robot motionless for IMU calibration.");
  pinMode(IMU_INT, INPUT); pinMode(IR_FL, INPUT_PULLUP); pinMode(IR_FR, INPUT_PULLUP); pinMode(IR_L, INPUT_PULLUP); pinMode(IR_R, INPUT_PULLUP);
  analogReadResolution(12); analogSetPinAttenuation(LINE_FL, ADC_11db); analogSetPinAttenuation(LINE_FR, ADC_11db); analogSetPinAttenuation(LINE_RL, ADC_11db); analogSetPinAttenuation(LINE_RR, ADC_11db);
  imuOK = startImu(); tofOK = startTof();
  Serial.printf("IMU=%s ToF=%s. Send R to record exactly %u samples, S to stop. Motors are untouched.\n", imuOK ? "ok" : "MISSING", tofOK ? "ok" : "MISSING", LOG_SAMPLES);
  xTaskCreatePinnedToCore(imuTask, "imu", 4096, nullptr, 5, nullptr, 0);
  xTaskCreatePinnedToCore(tofTask, "tof", 4096, nullptr, 3, nullptr, 0);
}

void loop() {
  if (Serial.available()) {
    const char command = toupper(Serial.read());
    if (command == 'R' && !recording) startRecording();
    else if (command == 'S' && recording) { recording = false; Serial.printf("# XUMO_LOG_STOPPED,samples=%u\n", sampleNumber); }
  }
  if (recording && (int32_t)(millis() - nextLogMs) >= 0) {
    printSample(sampleNumber++, readSensors()); nextLogMs += LOG_PERIOD_MS;
    if (sampleNumber >= LOG_SAMPLES) { recording = false; Serial.printf("# XUMO_LOG_END,samples=%u\n", sampleNumber); }
  }
  delay(1);
}
