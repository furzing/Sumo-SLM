/*
  Xumo standalone rules-only firmware for ESP32-S3 N16R8.

  Paste this whole file into Arduino IDE as XumoStandalone.ino. Install only:
    - esp32 by Espressif Systems (Boards Manager)
    - SparkFun ICM-20948 Arduino Library (Library Manager)
    - VL53L0X by Pololu (Library Manager)

  Board menu: ESP32S3 Dev Module, 16 MB flash, OPI PSRAM, 240 MHz,
  USB CDC on boot enabled. GY-53 must have PS tied to GND (direct I2C mode).

  WARNING: GPIO42 open = motors disabled. Connect GPIO42 to GND only after
  line calibration, sensor checks, and a wheels-off motor-direction test.
*/

#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <ICM_20948.h>
#include <VL53L0X.h>
#include <esp_timer.h>
#include <math.h>

// ------------------------------- Pinout ----------------------------------
// Four ML1 analogue line sensors. Power their signal side from 3.3 V.
constexpr uint8_t LINE_FL = 1, LINE_FR = 2, LINE_RL = 4, LINE_RR = 5;
// ICM-20948: SDI->GPIO8, SCLK->GPIO9, hard-wire NCS=3.3V for I2C.
// Mount X forward, Y left, Z up. AD0 may be GND or 3.3 V.
constexpr uint8_t IMU_SDA = 8, IMU_SCL = 9, IMU_INT = 6;
// GY-53 direct VL53L0X I2C mode: PS=GND, XSHUT connected.
constexpr uint8_t TOF_SDA = 21, TOF_SCL = 18, TOF_XSHUT = 7;
// JS40F outputs. Change IR_DETECTED_LEVEL after a bench test if needed.
constexpr uint8_t IR_FL = 10, IR_FR = 11, IR_L = 12, IR_R = 13;
constexpr uint8_t IR_DETECTED_LEVEL = LOW;
// IFX007T: INA/INB per motor, then one enable/INH for each half bridge.
constexpr uint8_t M_L_A = 14, M_L_B = 15, M_R_A = 16, M_R_B = 17;
constexpr uint8_t M_L_EN_A = 38, M_L_EN_B = 39, M_R_EN_A = 40, M_R_EN_B = 41;
constexpr uint8_t RUN_PIN = 42; // open=STOP, GND=RUN

// Change only after wheels-off direction testing.
constexpr bool LEFT_MOTOR_INVERTED = false;
constexpr bool RIGHT_MOTOR_INVERTED = true;

// ----------------------------- Match tuning ------------------------------
constexpr uint16_t LINE_BLACK_DEFAULT = 3000, LINE_WHITE_DEFAULT = 500;
constexpr uint16_t TOF_HARD_MAX_MM = 1450; // 154 cm dohyo; use <=680 for 77 cm mini ring.
constexpr uint16_t TOF_CONTACT_MM = 130, TOF_NEAR_MM = 250, TOF_ATTACK_MM = 800;
constexpr uint32_t TOF_STALE_MS = 100;
constexpr float ATTACK = 1.00f, TRACK_FAST = .82f, TRACK_SLOW = .30f;
constexpr float SEARCH = .56f, FAR_APPROACH = .42f;
constexpr uint32_t EDGE_PRIMARY_MS = 170, EDGE_RECOVERY_MS = 120, BREAK_MS = 180;
constexpr uint32_t MATCH_START_DELAY_MS = 5000; // Confirm your competition's rulebook.
constexpr float PUSH_G = .18f, IMPACT_G = .32f, UNEXPECTED_YAW_DPS = 180.0f;

enum Edge : uint8_t { CLEAR, FRONT_LEFT, FRONT_RIGHT, FRONT_BOTH, REAR_LEFT, REAR_RIGHT, REAR_BOTH, MULTIPLE };
enum Opponent : uint8_t { NONE, FRONT, O_FRONT_LEFT, O_FRONT_RIGHT, LEFT, RIGHT, AMBIGUOUS };
enum Range : uint8_t { INVALID, CONTACT, NEAR, MID, FAR };
enum Contact : uint8_t { NO_CONTACT, IMPACT, ATTACKING, LOSING_PUSH, SIDE_PUSH, UNCONTROLLED_ROTATION };
enum Action : uint8_t { STOP, SEARCH_LEFT, SEARCH_RIGHT, TRACK_LEFT, TRACK_RIGHT, ATTACK_STRAIGHT, ATTACK_CURVE_LEFT, ATTACK_CURVE_RIGHT, BREAK_LEFT, BREAK_RIGHT, EDGE_ESCAPE, RECOVER };

struct Frame {
  uint64_t us; uint16_t lineFL, lineFR, lineRL, lineRR; bool irFL, irFR, irL, irR;
  uint16_t tof; bool tofValid; uint32_t tofAge;
  float ax, ay, az, gx, gy, gz, leftApplied, rightApplied;
};
struct Situation { Edge edge; Opponent opponent; Range range; Contact contact; };
struct Command { float left, right; Action action; bool immediate; };
struct ImuData { float ax, ay, az, gx, gy, gz; };

TwoWire imuWire(0), tofWire(1);
ICM_20948_I2C imu;
VL53L0X tof;
Preferences prefs;
portMUX_TYPE sensorMux = portMUX_INITIALIZER_UNLOCKED;
portMUX_TYPE latestMux = portMUX_INITIALIZER_UNLOCKED;

bool imuOK = false, tofOK = false, motorsArmed = false, maintenance = false;
bool runRequested = false; uint32_t startReadyAt = 0;
bool logging = false, searchLeft = true, breakLeft = true;
float accelBiasX = 0, accelBiasY = 0, gyroBiasX = 0, gyroBiasY = 0, gyroBiasZ = 0;
ImuData imuCache{};
uint16_t tofMm = 0; bool tofValid = false; uint32_t tofUpdatedMs = 0;
uint16_t black[4], white[4]; bool onWhite[4]{};
float targetLeft = 0, targetRight = 0, appliedLeft = 0, appliedRight = 0; bool immediate = false;
uint16_t losingPushScore = 0;
uint32_t breakUntil = 0;
bool edgeActive = false, edgePrimary = false; uint32_t edgeUntil = 0;
Command edgeFirst{}, edgeSecond{};
Frame latestFrame{}; Situation latestSituation{}; Command latestCommand{};

constexpr uint8_t PWM_LA = 0, PWM_LB = 1, PWM_RA = 2, PWM_RB = 3;
constexpr uint16_t PWM_MAX = 1023;

float approach(float current, float target, float step) {
  if (current < target) return min(current + step, target);
  if (current > target) return max(current - step, target);
  return current;
}

void writeMotor(uint8_t a, uint8_t b, float value, bool inverted) {
  if (inverted) value = -value;
  const uint16_t duty = (uint16_t)(fabsf(value) * PWM_MAX);
  if (value > .001f) { ledcWrite(a, duty); ledcWrite(b, 0); }
  else if (value < -.001f) { ledcWrite(a, 0); ledcWrite(b, duty); }
  else { ledcWrite(a, 0); ledcWrite(b, 0); } // coast; safest unknown-driver default
}

void stopMotorsNow() {
  targetLeft = targetRight = appliedLeft = appliedRight = 0;
  ledcWrite(PWM_LA, 0); ledcWrite(PWM_LB, 0); ledcWrite(PWM_RA, 0); ledcWrite(PWM_RB, 0);
}

void armMotors(bool on) {
  motorsArmed = on;
  digitalWrite(M_L_EN_A, on); digitalWrite(M_L_EN_B, on);
  digitalWrite(M_R_EN_A, on); digitalWrite(M_R_EN_B, on);
  if (!on) stopMotorsNow();
}

void motorBegin() {
  pinMode(M_L_EN_A, OUTPUT); pinMode(M_L_EN_B, OUTPUT); pinMode(M_R_EN_A, OUTPUT); pinMode(M_R_EN_B, OUTPUT);
  ledcSetup(PWM_LA, 20000, 10); ledcSetup(PWM_LB, 20000, 10); ledcSetup(PWM_RA, 20000, 10); ledcSetup(PWM_RB, 20000, 10);
  ledcAttachPin(M_L_A, PWM_LA); ledcAttachPin(M_L_B, PWM_LB); ledcAttachPin(M_R_A, PWM_RA); ledcAttachPin(M_R_B, PWM_RB);
  armMotors(false);
}

void applyCommand(const Command& c) {
  targetLeft = constrain(c.left, -1.0f, 1.0f); targetRight = constrain(c.right, -1.0f, 1.0f); immediate = c.immediate;
}

void updateMotors() {
  if (!motorsArmed) { stopMotorsNow(); return; }
  const float step = immediate ? .08f : .02f; // 13 ms edge ramp / 50 ms normal ramp
  appliedLeft = approach(appliedLeft, targetLeft, step); appliedRight = approach(appliedRight, targetRight, step);
  writeMotor(PWM_LA, PWM_LB, appliedLeft, LEFT_MOTOR_INVERTED);
  writeMotor(PWM_RA, PWM_RB, appliedRight, RIGHT_MOTOR_INVERTED);
}

uint8_t linePin(uint8_t i) { const uint8_t pins[4] = {LINE_FL, LINE_FR, LINE_RL, LINE_RR}; return pins[i]; }

void lineBegin() {
  prefs.begin("xumo-line", false);
  for (uint8_t i = 0; i < 4; ++i) {
    char b[4], w[4]; snprintf(b, sizeof(b), "b%u", i); snprintf(w, sizeof(w), "w%u", i);
    black[i] = prefs.getUShort(b, LINE_BLACK_DEFAULT); white[i] = prefs.getUShort(w, LINE_WHITE_DEFAULT);
  }
}

void captureLine(bool isBlack) {
  uint32_t sum[4]{};
  for (uint16_t n = 0; n < 500; ++n) { for (uint8_t i = 0; i < 4; ++i) sum[i] += analogRead(linePin(i)); delay(2); }
  for (uint8_t i = 0; i < 4; ++i) {
    const uint16_t value = sum[i] / 500; char key[4]; snprintf(key, sizeof(key), "%c%u", isBlack ? 'b' : 'w', i);
    if (isBlack) black[i] = value; else white[i] = value; prefs.putUShort(key, value);
  }
}

void printCalibration() {
  Serial.println("sensor,black,white");
  const char* name[4] = {"front_left", "front_right", "rear_left", "rear_right"};
  for (uint8_t i = 0; i < 4; ++i) Serial.printf("%s,%u,%u\n", name[i], black[i], white[i]);
}

bool isWhite(uint8_t i, uint16_t raw) {
  const int span = (int)black[i] - white[i];
  if (abs(span) < 200) return onWhite[i]; // invalid calibration: do not suddenly change state
  const uint16_t trigger = white[i] + span * 35 / 100, clear = white[i] + span * 58 / 100;
  if (span > 0) {
    if (!onWhite[i] && raw <= trigger) onWhite[i] = true;
    else if (onWhite[i] && raw >= clear) onWhite[i] = false;
  } else {
    if (!onWhite[i] && raw >= trigger) onWhite[i] = true;
    else if (onWhite[i] && raw <= clear) onWhite[i] = false;
  }
  return onWhite[i];
}

Edge classifyEdge(const Frame& f) {
  const bool fl = isWhite(0, f.lineFL), fr = isWhite(1, f.lineFR), rl = isWhite(2, f.lineRL), rr = isWhite(3, f.lineRR);
  const uint8_t count = fl + fr + rl + rr;
  if (!count) return CLEAR;
  if (fl && fr && !rl && !rr) return FRONT_BOTH;
  if (rl && rr && !fl && !fr) return REAR_BOTH;
  if (count > 1) return MULTIPLE;
  if (fl) return FRONT_LEFT;
  if (fr) return FRONT_RIGHT;
  if (rl) return REAR_LEFT;
  return REAR_RIGHT;
}

void calibrateImu() {
  uint16_t n = 0; double ax = 0, ay = 0, gx = 0, gy = 0, gz = 0; const uint32_t deadline = millis() + 4000;
  while (n < 300 && (int32_t)(deadline - millis()) > 0) {
    if (!imu.dataReady()) { delay(2); continue; }
    imu.getAGMT(); ax += imu.accX() / 1000.0f; ay += imu.accY() / 1000.0f; gx += imu.gyrX(); gy += imu.gyrY(); gz += imu.gyrZ(); ++n;
  }
  if (n > 50) { accelBiasX = ax / n; accelBiasY = ay / n; gyroBiasX = gx / n; gyroBiasY = gy / n; gyroBiasZ = gz / n; }
}

bool imuBegin() {
  imuWire.begin(IMU_SDA, IMU_SCL, 400000);
  ICM_20948_Status_e status = imu.begin(imuWire, false); // AD0 low = 0x68
  if (status != ICM_20948_Stat_Ok) status = imu.begin(imuWire, true); // AD0 high = 0x69
  if (status != ICM_20948_Stat_Ok) return false;
  calibrateImu(); return true;
}

bool tofBegin() {
  pinMode(TOF_XSHUT, OUTPUT); digitalWrite(TOF_XSHUT, LOW); delay(5); digitalWrite(TOF_XSHUT, HIGH); delay(5);
  tofWire.begin(TOF_SDA, TOF_SCL, 400000); tof.setBus(&tofWire); tof.setTimeout(35);
  if (!tof.init()) return false;
  tof.setMeasurementTimingBudget(20000); tof.startContinuous(25); return true;
}

void imuTask(void*) {
  TickType_t wake = xTaskGetTickCount();
  while (true) {
    if (imuOK && imu.dataReady()) {
      imu.getAGMT(); ImuData next{imu.accX() / 1000.0f - accelBiasX, imu.accY() / 1000.0f - accelBiasY, imu.accZ() / 1000.0f,
                                  imu.gyrX() - gyroBiasX, imu.gyrY() - gyroBiasY, imu.gyrZ() - gyroBiasZ};
      portENTER_CRITICAL(&sensorMux); constexpr float a = .32f;
      imuCache.ax += a * (next.ax - imuCache.ax); imuCache.ay += a * (next.ay - imuCache.ay); imuCache.az += a * (next.az - imuCache.az);
      imuCache.gx += a * (next.gx - imuCache.gx); imuCache.gy += a * (next.gy - imuCache.gy); imuCache.gz += a * (next.gz - imuCache.gz);
      portEXIT_CRITICAL(&sensorMux);
    }
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(4));
  }
}

void tofTask(void*) {
  TickType_t wake = xTaskGetTickCount();
  while (true) {
    if (tofOK) {
      const uint16_t value = tof.readRangeContinuousMillimeters(); const bool valid = !tof.timeoutOccurred() && value > 15 && value <= TOF_HARD_MAX_MM;
      portENTER_CRITICAL(&sensorMux); tofMm = value; tofValid = valid; tofUpdatedMs = millis(); portEXIT_CRITICAL(&sensorMux);
    }
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(25));
  }
}

Frame readFrame() {
  Frame f{}; f.us = esp_timer_get_time();
  f.lineFL = analogRead(LINE_FL); f.lineFR = analogRead(LINE_FR); f.lineRL = analogRead(LINE_RL); f.lineRR = analogRead(LINE_RR);
  f.irFL = digitalRead(IR_FL) == IR_DETECTED_LEVEL; f.irFR = digitalRead(IR_FR) == IR_DETECTED_LEVEL;
  f.irL = digitalRead(IR_L) == IR_DETECTED_LEVEL; f.irR = digitalRead(IR_R) == IR_DETECTED_LEVEL;
  portENTER_CRITICAL(&sensorMux); const ImuData d = imuCache; f.tof = tofMm; f.tofValid = tofValid; const uint32_t updated = tofUpdatedMs; portEXIT_CRITICAL(&sensorMux);
  f.tofAge = updated ? millis() - updated : UINT32_MAX; if (f.tofAge > TOF_STALE_MS) f.tofValid = false;
  f.ax = d.ax; f.ay = d.ay; f.az = d.az; f.gx = d.gx; f.gy = d.gy; f.gz = d.gz; f.leftApplied = appliedLeft; f.rightApplied = appliedRight;
  return f;
}

Opponent opponentOf(const Frame& f) {
  if (f.irFL && f.irFR) return FRONT;
  if (f.irFL && f.irL) return O_FRONT_LEFT;
  if (f.irFR && f.irR) return O_FRONT_RIGHT;
  if (f.irFL) return O_FRONT_LEFT;
  if (f.irFR) return O_FRONT_RIGHT;
  if (f.irL && f.irR) return AMBIGUOUS;
  if (f.irL) return LEFT;
  if (f.irR) return RIGHT;
  return f.tofValid ? FRONT : NONE;
}

Range rangeOf(const Frame& f) {
  if (!f.tofValid) return (f.irFL || f.irFR || f.irL || f.irR) ? NEAR : INVALID;
  if (f.tof <= TOF_CONTACT_MM) return CONTACT;
  if (f.tof <= TOF_NEAR_MM) return NEAR;
  if (f.tof <= TOF_ATTACK_MM) return MID;
  return FAR;
}

Situation estimate(const Frame& f) {
  Situation s{classifyEdge(f), opponentOf(f), rangeOf(f), NO_CONTACT};
  const float forward = (f.leftApplied + f.rightApplied) * .5f, turn = (f.rightApplied - f.leftApplied) * .5f;
  const bool front = s.opponent == FRONT || s.opponent == O_FRONT_LEFT || s.opponent == O_FRONT_RIGHT;
  const bool close = s.range == CONTACT || s.range == NEAR;
  const bool unexpectedYaw = fabsf(f.gz - turn * 720.0f) > UNEXPECTED_YAW_DPS;
  const bool rearEdge = s.edge == REAR_LEFT || s.edge == REAR_RIGHT || s.edge == REAR_BOTH;
  if (front && close && forward > .60f) {
    if (f.ax < -PUSH_G) losingPushScore += 4; else if (unexpectedYaw) losingPushScore += 2; else if (losingPushScore) --losingPushScore;
    if (rearEdge) losingPushScore = 100;
  } else if (losingPushScore > 1) losingPushScore -= 2; else losingPushScore = 0;
  if (losingPushScore >= 18) { s.contact = LOSING_PUSH; return s; }
  if ((f.irR && f.ay > PUSH_G && unexpectedYaw) || (f.irL && f.ay < -PUSH_G && unexpectedYaw)) { s.contact = SIDE_PUSH; return s; }
  if (hypotf(f.ax, f.ay) > IMPACT_G && s.opponent != NONE) s.contact = IMPACT;
  else if (front && close && forward > .30f) s.contact = ATTACKING;
  else if (unexpectedYaw && fabsf(f.gz) > UNEXPECTED_YAW_DPS) s.contact = UNCONTROLLED_ROTATION;
  return s;
}

void startEdge(Edge edge, Opponent opponent, uint32_t now) {
  edgeActive = true; edgePrimary = true; edgeUntil = now + EDGE_PRIMARY_MS;
  switch (edge) {
    case FRONT_LEFT: edgeFirst = {-.55f, -1, EDGE_ESCAPE, true}; edgeSecond = {.65f, -.65f, RECOVER, true}; break;
    case FRONT_RIGHT: edgeFirst = {-1, -.55f, EDGE_ESCAPE, true}; edgeSecond = {-.65f, .65f, RECOVER, true}; break;
    case REAR_LEFT: edgeFirst = {1, .50f, EDGE_ESCAPE, true}; edgeSecond = {.65f, -.65f, RECOVER, true}; break;
    case REAR_RIGHT: edgeFirst = {.50f, 1, EDGE_ESCAPE, true}; edgeSecond = {-.65f, .65f, RECOVER, true}; break;
    case REAR_BOTH:
      if (opponent == RIGHT || opponent == O_FRONT_RIGHT) { edgeFirst = {.35f, 1, EDGE_ESCAPE, true}; edgeSecond = {-.55f, .70f, RECOVER, true}; }
      else { edgeFirst = {1, .35f, EDGE_ESCAPE, true}; edgeSecond = {.70f, -.55f, RECOVER, true}; } break;
    default: edgeFirst = {-1, -1, EDGE_ESCAPE, true}; edgeSecond = opponent == LEFT ? Command{.65f, -.65f, RECOVER, true} : Command{-.65f, .65f, RECOVER, true}; break;
  }
}

bool edgeOverride(const Situation& s, uint32_t now, Command& out) {
  if (!edgeActive && s.edge != CLEAR) startEdge(s.edge, s.opponent, now);
  if (!edgeActive) return false;
  if ((int32_t)(edgeUntil - now) > 0) { out = edgePrimary ? edgeFirst : edgeSecond; return true; }
  if (edgePrimary) { edgePrimary = false; edgeUntil = now + EDGE_RECOVERY_MS; out = edgeSecond; return true; }
  if (s.edge != CLEAR) { startEdge(s.edge, s.opponent, now); out = edgeFirst; return true; }
  edgeActive = false; return false;
}

Command normalPolicy(const Frame& f, const Situation& s) {
  const uint32_t now = f.us / 1000ULL;
  if ((int32_t)(breakUntil - now) > 0) return breakLeft ? Command{-.30f, .95f, BREAK_LEFT, true} : Command{.95f, -.30f, BREAK_RIGHT, true};
  if (s.contact == LOSING_PUSH || s.contact == SIDE_PUSH) {
    if (s.opponent == RIGHT || s.opponent == O_FRONT_RIGHT || f.irR) breakLeft = true;
    else if (s.opponent == LEFT || s.opponent == O_FRONT_LEFT || f.irL) breakLeft = false;
    else breakLeft = !breakLeft;
    breakUntil = now + BREAK_MS; return breakLeft ? Command{-.30f, .95f, BREAK_LEFT, true} : Command{.95f, -.30f, BREAK_RIGHT, true};
  }
  switch (s.opponent) {
    case FRONT: return s.range == FAR ? Command{FAR_APPROACH, FAR_APPROACH, ATTACK_STRAIGHT, false} : Command{ATTACK, ATTACK, ATTACK_STRAIGHT, false};
    case O_FRONT_LEFT: searchLeft = true; return {TRACK_SLOW, TRACK_FAST, ATTACK_CURVE_LEFT, false};
    case O_FRONT_RIGHT: searchLeft = false; return {TRACK_FAST, TRACK_SLOW, ATTACK_CURVE_RIGHT, false};
    case LEFT: searchLeft = true; return {-SEARCH, SEARCH, TRACK_LEFT, false};
    case RIGHT: searchLeft = false; return {SEARCH, -SEARCH, TRACK_RIGHT, false};
    case AMBIGUOUS: return {.35f, .35f, ATTACK_STRAIGHT, false};
    default: break;
  }
  if (f.tofValid) return {FAR_APPROACH, FAR_APPROACH, ATTACK_STRAIGHT, false};
  return searchLeft ? Command{-SEARCH, SEARCH, SEARCH_LEFT, false} : Command{SEARCH, -SEARCH, SEARCH_RIGHT, false};
}

void controlTask(void*) {
  TickType_t wake = xTaskGetTickCount(); bool wasRunning = false;
  while (true) {
    const uint32_t now = millis();
    const bool requested = digitalRead(RUN_PIN) == LOW && !maintenance;
    if (requested != runRequested) {
      runRequested = requested; startReadyAt = requested ? now + MATCH_START_DELAY_MS : 0;
      if (!requested) edgeActive = false;
    }
    const bool running = requested && (int32_t)(now - startReadyAt) >= 0;
    if (running != wasRunning) { armMotors(running); if (!running) edgeActive = false; wasRunning = running; }
    const Frame f = readFrame(); const Situation s = estimate(f); Command c{0, 0, STOP, true};
    if (running && !edgeOverride(s, millis(), c)) c = normalPolicy(f, s);
    applyCommand(c); updateMotors();
    portENTER_CRITICAL(&latestMux); latestFrame = f; latestSituation = s; latestCommand = c; portEXIT_CRITICAL(&latestMux);
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(1));
  }
}

void printStatus() {
  Frame f; Situation s; Command c; portENTER_CRITICAL(&latestMux); f = latestFrame; s = latestSituation; c = latestCommand; portEXIT_CRITICAL(&latestMux);
  Serial.printf("line=%u/%u/%u/%u ir=%u%u%u%u tof=%u valid=%u ax=%.2f ay=%.2f yaw=%.0f edge=%u opp=%u range=%u contact=%u cmd=%.2f/%.2f action=%u\n",
                f.lineFL, f.lineFR, f.lineRL, f.lineRR, f.irFL, f.irFR, f.irL, f.irR, f.tof, f.tofValid, f.ax, f.ay, f.gz,
                s.edge, s.opponent, s.range, s.contact, c.left, c.right, c.action);
}

void setup() {
  Serial.begin(115200); delay(700); Serial.println("\nXumo rules-only boot. Keep motionless while IMU calibrates.");
  pinMode(RUN_PIN, INPUT_PULLUP); pinMode(IMU_INT, INPUT);
  pinMode(IR_FL, INPUT_PULLUP); pinMode(IR_FR, INPUT_PULLUP); pinMode(IR_L, INPUT_PULLUP); pinMode(IR_R, INPUT_PULLUP);
  analogReadResolution(12); analogSetPinAttenuation(LINE_FL, ADC_11db); analogSetPinAttenuation(LINE_FR, ADC_11db); analogSetPinAttenuation(LINE_RL, ADC_11db); analogSetPinAttenuation(LINE_RR, ADC_11db);
  motorBegin(); lineBegin(); imuOK = imuBegin(); tofOK = tofBegin();
  Serial.printf("IMU=%s ToF=%s. GPIO42 open=STOP, GPIO42->GND=RUN. Commands: B black, W white, P print, L logging.\n", imuOK ? "ok" : "MISSING", tofOK ? "ok" : "MISSING");
  xTaskCreatePinnedToCore(imuTask, "imu", 4096, nullptr, 5, nullptr, 0);
  xTaskCreatePinnedToCore(tofTask, "tof", 4096, nullptr, 3, nullptr, 0);
  xTaskCreatePinnedToCore(controlTask, "control", 8192, nullptr, 10, nullptr, 1);
}

void loop() {
  if (Serial.available()) {
    const char ch = toupper(Serial.read());
    if (ch == 'B' || ch == 'W') {
      if (digitalRead(RUN_PIN) == LOW) Serial.println("Refused: disconnect RUN before calibration.");
      else { maintenance = true; delay(20); Serial.printf("Capturing %s for 1 second...\n", ch == 'B' ? "BLACK" : "WHITE"); captureLine(ch == 'B'); printCalibration(); maintenance = false; }
    } else if (ch == 'P') printCalibration();
    else if (ch == 'L') { logging = !logging; Serial.printf("logging=%s\n", logging ? "on" : "off"); }
    else if (ch == 'H') Serial.println("B=black calibration W=white calibration P=print L=toggle status");
  }
  static uint32_t last = 0;
  if (logging && millis() - last >= 20) { last = millis(); printStatus(); }
  delay(1);
}
