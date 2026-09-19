#include "runtime.hpp"

#include "../../include/xumo_config.hpp"

namespace xumo {

RobotRuntime::RobotRuntime(DecisionPolicy& policy)
    : policy_(policy), estimator_(lineCalibration_) {}

void RobotRuntime::begin() {
  Serial.begin(config::SERIAL_BAUD);
  delay(700);
  Serial.println("\nXumo controller booting. Keep robot motionless for IMU calibration.");

  pinMode(config::PIN_RUN_ENABLE, INPUT_PULLUP);
  motors_.begin();
  lineCalibration_.begin();
  const bool allSensors = sensors_.begin();

  Serial.printf("policy=%s imu=%s tof=%s all_sensors=%s\n",
                policy_.name(), sensors_.imuReady() ? "ok" : "missing",
                sensors_.tofReady() ? "ok" : "missing", allSensors ? "ok" : "degraded");
  Serial.println("RUN input is fail-safe: GPIO42 open=STOP, GPIO42 to GND=RUN.");
  Serial.println("Commands: B=calibrate black, W=calibrate white, P=print calibration, L=toggle CSV, H=help");

  xTaskCreatePinnedToCore(imuTaskEntry, "imu", 4096, this, 5, nullptr, 0);
  xTaskCreatePinnedToCore(tofTaskEntry, "tof", 4096, this, 3, nullptr, 0);
  xTaskCreatePinnedToCore(controlTaskEntry, "control", 8192, this, 10, nullptr, 1);
}

bool RobotRuntime::runEnabled() const {
  const bool level = digitalRead(config::PIN_RUN_ENABLE);
  return config::RUN_ENABLE_ACTIVE_LOW ? !level : level;
}

void RobotRuntime::imuTaskEntry(void* context) {
  static_cast<RobotRuntime*>(context)->imuTask();
}

void RobotRuntime::tofTaskEntry(void* context) {
  static_cast<RobotRuntime*>(context)->tofTask();
}

void RobotRuntime::controlTaskEntry(void* context) {
  static_cast<RobotRuntime*>(context)->controlTask();
}

void RobotRuntime::imuTask() {
  TickType_t lastWake = xTaskGetTickCount();
  const TickType_t period = pdMS_TO_TICKS(config::IMU_PERIOD_US / 1000);
  while (true) {
    sensors_.pollImu();
    vTaskDelayUntil(&lastWake, period);
  }
}

void RobotRuntime::tofTask() {
  TickType_t lastWake = xTaskGetTickCount();
  while (true) {
    sensors_.pollTof();
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(config::TOF_PERIOD_MS));
  }
}

void RobotRuntime::controlTask() {
  TickType_t lastWake = xTaskGetTickCount();
  const TickType_t period = pdMS_TO_TICKS(config::CONTROL_PERIOD_US / 1000);
  bool wasRunning = false;

  while (true) {
    const uint32_t nowMs = millis();
    const bool requested = runEnabled() && !maintenance_;
    if (requested != runRequested_) {
      runRequested_ = requested;
      startReadyAtMs_ = requested ? nowMs + config::MATCH_START_DELAY_MS : 0;
      if (!requested) edgeEscape_.reset();
    }
    const bool running = requested && static_cast<int32_t>(nowMs - startReadyAtMs_) >= 0;
    if (running != wasRunning) {
      motors_.arm(running);
      if (!running) edgeEscape_.reset();
      wasRunning = running;
    }

    SensorFrame frame = sensors_.snapshot(motors_.appliedLeft(), motors_.appliedRight());
    Situation situation = estimator_.update(frame);
    MotorCommand command{};

    if (!running) {
      command = {0.0f, 0.0f, ActionId::Stop, true};
    } else if (!edgeEscape_.update(situation, millis(), command)) {
      command = policy_.decide(frame, situation);
    }

    motors_.command(command);
    motors_.update();

    portENTER_CRITICAL(&latestMux_);
    latestFrame_ = frame;
    latestSituation_ = situation;
    latestCommand_ = command;
    portEXIT_CRITICAL(&latestMux_);
    vTaskDelayUntil(&lastWake, period);
  }
}

void RobotRuntime::printHeader() {
  Serial.println("t_us,line_fl,line_fr,line_rl,line_rr,ir_fl,ir_fr,ir_l,ir_r,tof_mm,tof_valid,tof_age_ms,"
                 "accel_fwd_g,accel_left_g,accel_up_g,gyro_x_dps,gyro_y_dps,gyro_yaw_dps,"
                 "cmd_l,cmd_r,edge,opponent,range,contact,push,action,policy");
  headerPrinted_ = true;
}

void RobotRuntime::printLatest() {
  SensorFrame f;
  Situation s;
  MotorCommand c;
  portENTER_CRITICAL(&latestMux_);
  f = latestFrame_;
  s = latestSituation_;
  c = latestCommand_;
  portEXIT_CRITICAL(&latestMux_);

  Serial.printf("%llu,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%lu,%.4f,%.4f,%.4f,%.2f,%.2f,%.2f,"
                "%.3f,%.3f,%u,%u,%u,%u,%u,%u,%s\n",
                static_cast<unsigned long long>(f.timestampUs), f.lineFrontLeft, f.lineFrontRight,
                f.lineRearLeft, f.lineRearRight,
                f.irFrontLeft, f.irFrontRight, f.irLeft, f.irRight, f.tofMm, f.tofValid,
                static_cast<unsigned long>(f.tofAgeMs), f.accelForwardG, f.accelLeftG, f.accelUpG,
                f.gyroRollDps, f.gyroPitchDps, f.gyroYawDps, c.left, c.right,
                static_cast<unsigned>(s.edge), static_cast<unsigned>(s.opponent),
                static_cast<unsigned>(s.range), static_cast<unsigned>(s.contact),
                static_cast<unsigned>(s.push), static_cast<unsigned>(c.action), policy_.name());
}

void RobotRuntime::handleConsole() {
  if (!Serial.available()) return;
  const char command = static_cast<char>(toupper(Serial.read()));
  if (command == 'L') {
    logging_ = !logging_;
    headerPrinted_ = false;
    Serial.printf("CSV logging %s\n", logging_ ? "enabled" : "disabled");
  } else if (command == 'P') {
    lineCalibration_.print(Serial);
  } else if (command == 'B' || command == 'W') {
    if (runEnabled()) {
      Serial.println("Calibration refused: disconnect/open RUN first.");
      return;
    }
    maintenance_ = true;
    delay(20);
    Serial.printf("Capturing %s for one second. Keep all four sensors over that surface.\n",
                  command == 'B' ? "BLACK" : "WHITE");
    if (command == 'B') lineCalibration_.captureBlack();
    else lineCalibration_.captureWhite();
    lineCalibration_.print(Serial);
    maintenance_ = false;
  } else if (command == 'H') {
    Serial.println("B black calibration | W white calibration | P print calibration | L toggle CSV");
  }
}

void RobotRuntime::service() {
  handleConsole();
  if (!logging_) {
    delay(2);
    return;
  }
  const uint32_t now = millis();
  if (now - lastLogMs_ < config::LOG_PERIOD_MS) {
    delay(1);
    return;
  }
  lastLogMs_ = now;
  if (!headerPrinted_) printHeader();
  printLatest();
}

} // namespace xumo
