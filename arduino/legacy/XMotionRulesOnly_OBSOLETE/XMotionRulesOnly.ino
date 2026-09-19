/*
  XMotion Mega V2, no-AI sumo rules controller.

  Arduino IDE board: Arduino Leonardo (ATmega32U4).
  This version intentionally uses the motor drivers built into XMotion, four
  ML1 line sensors, and four JS40F opponent sensors. It is the safe first
  field baseline before adding 3.3V I2C level shifting for ICM-20948 and ToF.

  Sensor terminals from the XMotion Mega V2 silk screen:
    Lines: A0 front-left, A1 front-right, A2 rear-left, A3 rear-right
    IR:    D0 front-left, D1 front-right, D14 left, D12 right
  Motor silk screen:
    Left: D9 PWM, D5 DIR       Right: D10 PWM, D13 DIR
  Start/MicroStart input: D11, active LOW. It starts after five seconds.
*/

#include <Arduino.h>
#include <EEPROM.h>

constexpr uint8_t LINE_FL = A0, LINE_FR = A1, LINE_RL = A2, LINE_RR = A3;
constexpr uint8_t IR_FL = 0, IR_FR = 1, IR_L = 14, IR_R = 12;
constexpr uint8_t START_PIN = 11;
constexpr uint8_t LEFT_PWM = 9, LEFT_DIR = 5, RIGHT_PWM = 10, RIGHT_DIR = 13;

constexpr uint8_t IR_DETECTED_LEVEL = HIGH; // JS40F normally outputs HIGH when it sees an opponent.
constexpr bool LEFT_INVERTED = false;        // Change only after wheels-up direction test.
constexpr bool RIGHT_INVERTED = false;
constexpr uint32_t START_DELAY_MS = 5000;
constexpr uint32_t EDGE_PRIMARY_MS = 170, EDGE_RECOVERY_MS = 120, BREAK_MS = 180;
constexpr int ATTACK = 255, TRACK_FAST = 210, TRACK_SLOW = 78, SEARCH = 145;

enum Edge : uint8_t { CLEAR, FRONT_LEFT, FRONT_RIGHT, FRONT_BOTH, REAR_LEFT, REAR_RIGHT, REAR_BOTH, MULTIPLE };
enum Opponent : uint8_t { NONE, FRONT, O_FRONT_LEFT, O_FRONT_RIGHT, LEFT, RIGHT, AMBIGUOUS };
enum Action : uint8_t { STOP, SEARCH_LEFT, SEARCH_RIGHT, TRACK_LEFT, TRACK_RIGHT, ATTACK_STRAIGHT, CURVE_LEFT, CURVE_RIGHT, BREAK_LEFT, BREAK_RIGHT, EDGE_ESCAPE, RECOVER };
struct Command { int left, right; Action action; };

struct Calibration { uint16_t black[4]; uint16_t white[4]; uint16_t magic; };
constexpr uint16_t CAL_MAGIC = 0x5855;
Calibration calibration{};
bool onWhite[4]{};
bool requested = false, running = false, searchLeft = true, breakLeft = true, logging = false;
uint32_t startReadyAt = 0, breakUntil = 0, edgeUntil = 0, lastLogMs = 0;
bool edgeActive = false, edgePrimary = false;
Command edgeFirst{}, edgeSecond{};

void setMotor(uint8_t pwm, uint8_t dir, int value, bool inverted) {
  value = constrain(value, -255, 255);
  if (inverted) value = -value;
  digitalWrite(dir, value >= 0 ? HIGH : LOW);
  analogWrite(pwm, abs(value));
}

void drive(const Command& c) {
  setMotor(LEFT_PWM, LEFT_DIR, c.left, LEFT_INVERTED);
  setMotor(RIGHT_PWM, RIGHT_DIR, c.right, RIGHT_INVERTED);
}

void stopMotors() { analogWrite(LEFT_PWM, 0); analogWrite(RIGHT_PWM, 0); }

uint8_t linePin(uint8_t i) { const uint8_t p[4] = {LINE_FL, LINE_FR, LINE_RL, LINE_RR}; return p[i]; }

void loadCalibration() {
  EEPROM.get(0, calibration);
  if (calibration.magic != CAL_MAGIC) {
    calibration.magic = CAL_MAGIC;
    for (uint8_t i = 0; i < 4; ++i) { calibration.black[i] = 800; calibration.white[i] = 100; }
    EEPROM.put(0, calibration);
  }
}

void captureSurface(bool black) {
  uint32_t sum[4]{};
  for (uint16_t sample = 0; sample < 500; ++sample) {
    for (uint8_t i = 0; i < 4; ++i) sum[i] += analogRead(linePin(i));
    delay(2);
  }
  for (uint8_t i = 0; i < 4; ++i) (black ? calibration.black[i] : calibration.white[i]) = sum[i] / 500;
  EEPROM.put(0, calibration);
}

void printCalibration() {
  Serial.println(F("sensor,black,white"));
  const char* name[4] = {"front_left", "front_right", "rear_left", "rear_right"};
  for (uint8_t i = 0; i < 4; ++i) Serial.print(name[i]), Serial.print(','), Serial.print(calibration.black[i]), Serial.print(','), Serial.println(calibration.white[i]);
}

bool whiteAt(uint8_t i, uint16_t raw) {
  const int sample = raw;
  const int span = (int)calibration.black[i] - calibration.white[i];
  if (abs(span) < 40) return onWhite[i]; // Refuse a bad calibration.
  const int trigger = calibration.white[i] + span * 35 / 100;
  const int clear = calibration.white[i] + span * 58 / 100;
  if (span > 0) {
    if (!onWhite[i] && sample <= trigger) onWhite[i] = true;
    else if (onWhite[i] && sample >= clear) onWhite[i] = false;
  } else {
    if (!onWhite[i] && sample >= trigger) onWhite[i] = true;
    else if (onWhite[i] && sample <= clear) onWhite[i] = false;
  }
  return onWhite[i];
}

Edge readEdge(uint16_t fl, uint16_t fr, uint16_t rl, uint16_t rr) {
  const bool a = whiteAt(0, fl), b = whiteAt(1, fr), c = whiteAt(2, rl), d = whiteAt(3, rr);
  const uint8_t count = a + b + c + d;
  if (!count) return CLEAR;
  if (a && b && !c && !d) return FRONT_BOTH;
  if (c && d && !a && !b) return REAR_BOTH;
  if (count > 1) return MULTIPLE;
  if (a) return FRONT_LEFT;
  if (b) return FRONT_RIGHT;
  if (c) return REAR_LEFT;
  return REAR_RIGHT;
}

Opponent readOpponent(bool fl, bool fr, bool left, bool right) {
  if (fl && fr) return FRONT;
  if (fl && left) return O_FRONT_LEFT;
  if (fr && right) return O_FRONT_RIGHT;
  if (fl) return O_FRONT_LEFT;
  if (fr) return O_FRONT_RIGHT;
  if (left && right) return AMBIGUOUS;
  if (left) return LEFT;
  if (right) return RIGHT;
  return NONE;
}

void beginEdge(Edge edge, Opponent opponent, uint32_t now) {
  edgeActive = true; edgePrimary = true; edgeUntil = now + EDGE_PRIMARY_MS;
  switch (edge) {
    case FRONT_LEFT: edgeFirst = {-145, -255, EDGE_ESCAPE}; edgeSecond = {165, -165, RECOVER}; break;
    case FRONT_RIGHT: edgeFirst = {-255, -145, EDGE_ESCAPE}; edgeSecond = {-165, 165, RECOVER}; break;
    case REAR_LEFT: edgeFirst = {255, 125, EDGE_ESCAPE}; edgeSecond = {165, -165, RECOVER}; break;
    case REAR_RIGHT: edgeFirst = {125, 255, EDGE_ESCAPE}; edgeSecond = {-165, 165, RECOVER}; break;
    case REAR_BOTH:
      if (opponent == RIGHT || opponent == O_FRONT_RIGHT) { edgeFirst = {90, 255, EDGE_ESCAPE}; edgeSecond = {-140, 175, RECOVER}; }
      else { edgeFirst = {255, 90, EDGE_ESCAPE}; edgeSecond = {175, -140, RECOVER}; }
      break;
    default: edgeFirst = {-255, -255, EDGE_ESCAPE}; edgeSecond = opponent == LEFT ? Command{165, -165, RECOVER} : Command{-165, 165, RECOVER}; break;
  }
}

bool edgeOverride(Edge edge, Opponent opponent, uint32_t now, Command& out) {
  if (!edgeActive && edge != CLEAR) beginEdge(edge, opponent, now);
  if (!edgeActive) return false;
  if ((int32_t)(edgeUntil - now) > 0) { out = edgePrimary ? edgeFirst : edgeSecond; return true; }
  if (edgePrimary) { edgePrimary = false; edgeUntil = now + EDGE_RECOVERY_MS; out = edgeSecond; return true; }
  if (edge != CLEAR) { beginEdge(edge, opponent, now); out = edgeFirst; return true; }
  edgeActive = false; return false;
}

Command rules(Opponent opponent, uint32_t now) {
  if ((int32_t)(breakUntil - now) > 0) return breakLeft ? Command{-80, 240, BREAK_LEFT} : Command{240, -80, BREAK_RIGHT};
  switch (opponent) {
    case FRONT: return {ATTACK, ATTACK, ATTACK_STRAIGHT};
    case O_FRONT_LEFT: searchLeft = true; return {TRACK_SLOW, TRACK_FAST, CURVE_LEFT};
    case O_FRONT_RIGHT: searchLeft = false; return {TRACK_FAST, TRACK_SLOW, CURVE_RIGHT};
    case LEFT: searchLeft = true; return {-SEARCH, SEARCH, TRACK_LEFT};
    case RIGHT: searchLeft = false; return {SEARCH, -SEARCH, TRACK_RIGHT};
    case AMBIGUOUS: return {95, 95, ATTACK_STRAIGHT};
    default: return searchLeft ? Command{-SEARCH, SEARCH, SEARCH_LEFT} : Command{SEARCH, -SEARCH, SEARCH_RIGHT};
  }
}

void handleSerial() {
  if (!Serial.available()) return;
  const char c = toupper(Serial.read());
  if (c == 'B' || c == 'W') {
    if (running) { Serial.println(F("Calibration refused while running.")); return; }
    Serial.println(c == 'B' ? F("Black capture: keep all four sensors on black for one second.") : F("White capture: keep all four sensors on white for one second."));
    captureSurface(c == 'B'); printCalibration();
  } else if (c == 'P') printCalibration();
  else if (c == 'L') { logging = !logging; Serial.println(logging ? F("logging=on") : F("logging=off")); }
}

void setup() {
  pinMode(LEFT_PWM, OUTPUT); pinMode(LEFT_DIR, OUTPUT); pinMode(RIGHT_PWM, OUTPUT); pinMode(RIGHT_DIR, OUTPUT); stopMotors();
  pinMode(START_PIN, INPUT_PULLUP);
  pinMode(IR_FL, INPUT_PULLUP); pinMode(IR_FR, INPUT_PULLUP); pinMode(IR_L, INPUT_PULLUP); pinMode(IR_R, INPUT_PULLUP);
  analogReference(DEFAULT); loadCalibration();
  Serial.begin(115200); delay(700);
  Serial.println(F("XMotion no-AI rules controller. B=black W=white P=print L=log. Start D11 is active LOW."));
}

void loop() {
  const uint32_t now = millis();
  const bool request = digitalRead(START_PIN) == LOW;
  if (request != requested) { requested = request; startReadyAt = request ? now + START_DELAY_MS : 0; if (!request) { running = false; edgeActive = false; stopMotors(); } }
  if (requested && !running && (int32_t)(now - startReadyAt) >= 0) running = true;

  const uint16_t lineFL = analogRead(LINE_FL), lineFR = analogRead(LINE_FR), lineRL = analogRead(LINE_RL), lineRR = analogRead(LINE_RR);
  const bool irFL = digitalRead(IR_FL) == IR_DETECTED_LEVEL, irFR = digitalRead(IR_FR) == IR_DETECTED_LEVEL;
  const bool irL = digitalRead(IR_L) == IR_DETECTED_LEVEL, irR = digitalRead(IR_R) == IR_DETECTED_LEVEL;
  const Edge edge = readEdge(lineFL, lineFR, lineRL, lineRR); const Opponent opponent = readOpponent(irFL, irFR, irL, irR);
  Command command{0, 0, STOP};
  if (running && !edgeOverride(edge, opponent, now, command)) command = rules(opponent, now);
  if (running) drive(command); else stopMotors();

  handleSerial();
  if (logging && now - lastLogMs >= 20) {
    lastLogMs = now;
    Serial.print(now); Serial.print(','); Serial.print(lineFL); Serial.print(','); Serial.print(lineFR); Serial.print(','); Serial.print(lineRL); Serial.print(','); Serial.print(lineRR);
    Serial.print(','); Serial.print(irFL); Serial.print(','); Serial.print(irFR); Serial.print(','); Serial.print(irL); Serial.print(','); Serial.print(irR); Serial.print(','); Serial.print(edge); Serial.print(','); Serial.println(opponent);
  }
}
