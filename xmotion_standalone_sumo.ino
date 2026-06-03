/*
 * XMotion Standalone Sumo Robot
 * Pure sensor-based logic without ESP32 or AI
 * Designed for XMotion Mega V2 with 5 IR sensors + 4 edge sensors + IMU
 */

// No IMU - removed for simplicity

// === SENSOR PINS ===
// IR Sensors (4 total) - Digital
#define IR_FRONT       12    // Front IR
#define IR_LEFT         1    // Left IR  
#define IR_RIGHT        4    // Right IR
#define IR_FRONT_LEFT   0   // Front Left IR

// Edge Sensors (4 total) - Analog - Corner placement
#define EDGE_FRONT_LEFT     A1   // Front-left corner
#define EDGE_FRONT_RIGHT    A2   // Front-right corner
#define EDGE_BACK_LEFT      A4   // Back-left corner
#define EDGE_BACK_RIGHT     A5   // Back-right corner

// Motor Pins (4 motors - 2 pairs)
#define MOTOR_LEFT_PWM   9   // Left motors PWM (both left motors)
#define MOTOR_LEFT_DIR   5   // Left motors Direction (both left motors)
#define MOTOR_RIGHT_PWM 10   // Right motors PWM (both right motors)
#define MOTOR_RIGHT_DIR 13   // Right motors Direction (both right motors)

// === GLOBAL VARIABLES ===

// IR Sensor readings (Digital)
bool irReadings[4] = {false, false, false, false};

// Edge sensor readings (Analog - white = danger, black = safe)
// Corner sensors: [front_left, front_right, back_left, back_right]
float edgeReadings[4] = {0, 0, 0, 0};
bool edgeDetected = false;
float edgeThreshold = 0.7;  // Above this = white (danger)

// Robot state
enum RobotState {
  SEARCH_PATTERN,
  AGGRESSIVE_ATTACK,
  TACTICAL_POSITIONING,
  COUNTER_ATTACK,
  EMERGENCY_RETREAT,
  EDGE_AVOIDANCE,
  STABILIZE,
  DEFENSIVE_GUARD,      // NEW: Defend against stronger opponent
  RING_CENTER_CONTROL,  // NEW: Control ring center
  OPPONENT_PUSH_BACK,   // NEW: Push opponent away from center
  MATCH_END_RUSH        // NEW: Final rush when time is running out
};

RobotState currentState = SEARCH_PATTERN;
unsigned long lastStateChange = 0;
unsigned long matchStartTime = 0;
bool matchStarted = false;

// Motor speeds (4 motors - 2 pairs)
int leftMotorSpeed = 0;   // Controls both left motors
int rightMotorSpeed = 0;  // Controls both right motors

// Voltage protection for 16V battery (motors rated for 12V)
const int MAX_MOTOR_SPEED = 255;  // Full PWM for 12V battery
const int NORMAL_SPEED = 200;     // Normal operating speed
const int FAST_SPEED = 240;       // Fast speed for attacks

// Function declarations

void setup() {
  Serial.begin(115200);
  Serial.println("Sumo Robot Starting...");
  
  // Initialize motor pins (4 motors - 2 pairs)
  pinMode(MOTOR_LEFT_PWM, OUTPUT);   // Left side PWM (both left motors)
  pinMode(MOTOR_LEFT_DIR, OUTPUT);   // Left side Direction (both left motors)
  pinMode(MOTOR_RIGHT_PWM, OUTPUT);  // Right side PWM (both right motors)
  pinMode(MOTOR_RIGHT_DIR, OUTPUT);  // Right side Direction (both right motors)
  
  // Initialize IR sensor pins (Digital)
  pinMode(IR_FRONT, INPUT);
  pinMode(IR_LEFT, INPUT);
  pinMode(IR_RIGHT, INPUT);
  pinMode(IR_FRONT_LEFT, INPUT);
  
  // Stop all motors initially
  stopAllMotors();
  
  Serial.println("Ready!");
  Serial.println("Type 't' for test, 'h' for help");
  
  // Start match automatically after 3 seconds
  delay(1500);
  matchStartTime = millis();
  matchStarted = true;
  Serial.println("🏁 MATCH STARTED!");
  Serial.println("⚡ Sumo robot is now active!");
}

void loop() {
  // Check for serial commands
  checkSerialCommands();
  
  // Read all sensors
  readSensors();
  
  // Make decision based on sensor data
  makeDecision();
  
  // Execute motor commands
  executeMotors();
  
  // Print status every 100ms
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 100) {
    printStatus();
    lastPrint = millis();
  }
  
  delay(20);  // 50Hz control loop
}

void readSensors() {
  // Read IR sensors (Digital - HIGH when opponent detected)
  irReadings[0] = digitalRead(IR_FRONT);        // Front
  irReadings[1] = digitalRead(IR_LEFT);         // Left
  irReadings[2] = digitalRead(IR_RIGHT);        // Right
  irReadings[3] = digitalRead(IR_FRONT_LEFT);   // Front Left
  
  // Read edge sensors (Analog - black = danger, white = safe)
  // Corner sensors: [front_left, front_right, back_left, back_right]
  edgeReadings[0] = analogRead(EDGE_FRONT_LEFT) / 1023.0;   // Front-left corner
  edgeReadings[1] = analogRead(EDGE_FRONT_RIGHT) / 1023.0;  // Front-right corner
  edgeReadings[2] = analogRead(EDGE_BACK_LEFT) / 1023.0;     // Back-left corner
  edgeReadings[3] = analogRead(EDGE_BACK_RIGHT) / 1023.0;   // Back-right corner
  
  // Check if any edge is detected (white = danger)
  edgeDetected = (edgeReadings[0] > edgeThreshold) || 
                 (edgeReadings[1] > edgeThreshold) ||
                 (edgeReadings[2] > edgeThreshold) || 
                 (edgeReadings[3] > edgeThreshold);
}

void makeDecision() {
  RobotState newState = currentState;
  
  // Priority 1: Edge detection (highest priority)
  if (edgeDetected) {
    newState = EMERGENCY_RETREAT;
  }
  // Priority 2: Opponent detection
  else if (isOpponentDetected()) {
    if (isOpponentBehind()) {
      newState = COUNTER_ATTACK;
    }
    else if (isBeingPushed()) {
      if (isStrongerOpponent()) {
        newState = DEFENSIVE_GUARD;  // NEW: Defend against stronger opponent
      } else {
        newState = TACTICAL_POSITIONING;
      }
    }
    else if (isCloseOpponent()) {
      if (isNearRingCenter()) {
        newState = RING_CENTER_CONTROL;  // NEW: Control center
      } else {
        newState = AGGRESSIVE_ATTACK;
      }
    }
    else if (isOpponentNearEdge()) {
      newState = OPPONENT_PUSH_BACK;  // NEW: Push opponent to edge
    }
    else {
      newState = TACTICAL_POSITIONING;
    }
  }
  // Priority 5: No opponent - control center
  else {
    if (isNearRingCenter()) {
      newState = RING_CENTER_CONTROL;  // NEW: Control center when no opponent
    } else {
      newState = SEARCH_PATTERN;
    }
  }
  
  // Change state if needed
  if (newState != currentState) {
    currentState = newState;
    lastStateChange = millis();
    Serial.print("State: ");
    Serial.println(getStateName(currentState));
  }
}

bool isOpponentDetected() {
  // Prioritize front IR detection
  if (irReadings[0]) {  // Front IR
    return true;
  }
  // Check other sensors
  for (int i = 1; i < 4; i++) {
    if (irReadings[i]) {
      return true;
    }
  }
  return false;
}

bool isOpponentBehind() {
  return false;  // No back sensor - removed
}

bool isBeingPushed() {
  return false;  // No IMU - removed
}

bool isCloseOpponent() {
  // Count how many IR sensors are detecting opponent
  int count = 0;
  for (int i = 0; i < 4; i++) {
    if (irReadings[i]) count++;
  }
  return count >= 2;  // Multiple sensors = close opponent
}



bool isStrongerOpponent() {
  return false;  // No IMU - removed
}

bool isNearRingCenter() {
  // Estimate if we're near ring center (no edge sensors active)
  return !edgeDetected && 
         edgeReadings[0] < 0.3 && edgeReadings[1] < 0.3 && 
         edgeReadings[2] < 0.3 && edgeReadings[3] < 0.3;
}

bool isOpponentNearEdge() {
  // Check if opponent is near edge (opponent detected + edge nearby)
  return isOpponentDetected() && 
         (edgeReadings[0] > 0.4 || edgeReadings[1] > 0.4 || 
          edgeReadings[2] > 0.4 || edgeReadings[3] > 0.4);
}

void executeMotors() {
  switch (currentState) {
    case SEARCH_PATTERN:
      executeSearchPattern();
      break;
    case AGGRESSIVE_ATTACK:
      executeAggressiveAttack();
      break;
    case TACTICAL_POSITIONING:
      executeTacticalPositioning();
      break;
    case COUNTER_ATTACK:
      executeCounterAttack();
      break;
    case EMERGENCY_RETREAT:
      executeEmergencyRetreat();
      break;
    case EDGE_AVOIDANCE:
      executeEdgeAvoidance();
      break;
    case STABILIZE:
      executeStabilize();
      break;
    case DEFENSIVE_GUARD:
      executeDefensiveGuard();
      break;
    case RING_CENTER_CONTROL:
      executeRingCenterControl();
      break;
    case OPPONENT_PUSH_BACK:
      executeOpponentPushBack();
      break;
    case MATCH_END_RUSH:
      executeMatchEndRush();
      break;
  }
}

void executeSearchPattern() {
  // Rotate to search for opponent
  setMotorSpeeds(NORMAL_SPEED, -NORMAL_SPEED);
}

void executeAggressiveAttack() {
  // Smart directional attack based on opponent position
  if (irReadings[0]) {  // Front
    setMotorSpeeds(MAX_MOTOR_SPEED, MAX_MOTOR_SPEED);  // Forward attack
  }
  else if (irReadings[1]) {  // Left
    setMotorSpeeds(FAST_SPEED, MAX_MOTOR_SPEED);  // Turn right to face opponent
  }
  else if (irReadings[2]) {  // Right
    setMotorSpeeds(MAX_MOTOR_SPEED, FAST_SPEED);  // Turn left to face opponent
  }
  else if (irReadings[4]) {  // Front Left
    setMotorSpeeds(FAST_SPEED, MAX_MOTOR_SPEED);  // Slight right turn
  }
  else {  // Default forward attack
    setMotorSpeeds(MAX_MOTOR_SPEED, MAX_MOTOR_SPEED);
  }
}

void executeTacticalPositioning() {
  // Smart positioning against stronger opponents
  if (isBeingPushed()) {
    // Turn away to get behind opponent
    if (irReadings[0] || irReadings[4]) {  // Front or Front Left
      setMotorSpeeds(-FAST_SPEED, FAST_SPEED);  // Sharp right turn
    }
    else if (irReadings[1]) {  // Left
      setMotorSpeeds(FAST_SPEED, -FAST_SPEED);  // Sharp left turn
    }
    else if (irReadings[2]) {  // Right
      setMotorSpeeds(-FAST_SPEED, FAST_SPEED);  // Sharp right turn
    }
    else {
      setMotorSpeeds(-NORMAL_SPEED, NORMAL_SPEED);  // Default turn
    }
  } else {
    // Normal positioning
    setMotorSpeeds(FAST_SPEED, FAST_SPEED);
  }
}

void executeCounterAttack() {
  // Sharp counter attack when opponent is behind
  setMotorSpeeds(MAX_MOTOR_SPEED, MAX_MOTOR_SPEED);
}

void executeEmergencyRetreat() {
  // Emergency retreat from corner edges
  // Corner sensors: [front_left, front_right, back_left, back_right]
  
  // Front sensors see white - move backward
  if (edgeReadings[0] > edgeThreshold || edgeReadings[1] > edgeThreshold) {
    setMotorSpeeds(-MAX_MOTOR_SPEED, -MAX_MOTOR_SPEED);
  }
  // Back sensors see white - move forward
  else if (edgeReadings[2] > edgeThreshold || edgeReadings[3] > edgeThreshold) {
    setMotorSpeeds(MAX_MOTOR_SPEED, MAX_MOTOR_SPEED);
  }
  else {
    setMotorSpeeds(0, 0);  // Stop
  }
}

void executeEdgeAvoidance() {
  // Sharp edge avoidance when opponent is behind and edge is nearby
  // Corner sensors: [front_left, front_right, back_left, back_right]
  
  // Front sensors see white - move backward
  if (edgeReadings[0] > edgeThreshold || edgeReadings[1] > edgeThreshold) {
    setMotorSpeeds(-MAX_MOTOR_SPEED, -MAX_MOTOR_SPEED);
  }
  // Back sensors see white - move forward
  else if (edgeReadings[2] > edgeThreshold || edgeReadings[3] > edgeThreshold) {
    setMotorSpeeds(MAX_MOTOR_SPEED, MAX_MOTOR_SPEED);
  }
  else {
    setMotorSpeeds(MAX_MOTOR_SPEED, MAX_MOTOR_SPEED);  // Forward attack
  }
}

void executeStabilize() {
  // Stop and stabilize
  setMotorSpeeds(0, 0);
}

// NEW: Critical missing strategies for competitive advantage
void executeDefensiveGuard() {
  // Defend against stronger opponent - avoid head-to-head
  if (irReadings[0]) {  // Opponent in front
    // Turn away to get behind opponent
    if (irReadings[1] || irReadings[4]) {  // Left or Front Left
      setMotorSpeeds(-FAST_SPEED, FAST_SPEED);  // Sharp right turn
    } else {
      setMotorSpeeds(FAST_SPEED, -FAST_SPEED);  // Sharp left turn
    }
  } else if (irReadings[1]) {  // Left
    setMotorSpeeds(FAST_SPEED, -FAST_SPEED);  // Turn left to get behind
  } else if (irReadings[2]) {  // Right
    setMotorSpeeds(-FAST_SPEED, FAST_SPEED);  // Turn right to get behind
  } else {
    setMotorSpeeds(NORMAL_SPEED, NORMAL_SPEED);  // Move forward cautiously
  }
}

void executeRingCenterControl() {
  // Control ring center - maintain position
  if (isOpponentDetected()) {
    // Opponent detected - attack from center
    if (irReadings[0]) {  // Front
      setMotorSpeeds(MAX_MOTOR_SPEED, MAX_MOTOR_SPEED);  // Forward attack
    } else if (irReadings[1]) {  // Left
      setMotorSpeeds(FAST_SPEED, MAX_MOTOR_SPEED);  // Turn right
    } else if (irReadings[2]) {  // Right
      setMotorSpeeds(MAX_MOTOR_SPEED, FAST_SPEED);  // Turn left
    } else {
      setMotorSpeeds(FAST_SPEED, FAST_SPEED);  // Move forward
    }
  } else {
    // No opponent - maintain center position
    setMotorSpeeds(0, 0);  // Stop and wait
  }
}

void executeOpponentPushBack() {
  // Push opponent away from center toward edge
  if (irReadings[0]) {  // Opponent in front
    setMotorSpeeds(MAX_MOTOR_SPEED, MAX_MOTOR_SPEED);  // Forward push
  } else if (irReadings[1]) {  // Left
    setMotorSpeeds(FAST_SPEED, MAX_MOTOR_SPEED);  // Turn right to push
  } else if (irReadings[2]) {  // Right
    setMotorSpeeds(MAX_MOTOR_SPEED, FAST_SPEED);  // Turn left to push
  } else if (irReadings[4]) {  // Front Left
    setMotorSpeeds(FAST_SPEED, MAX_MOTOR_SPEED);  // Turn right to push
  } else {
    setMotorSpeeds(FAST_SPEED, FAST_SPEED);  // Move forward
  }
}

void executeMatchEndRush() {
  // Final rush - go all out for the win!
  if (isOpponentDetected()) {
    // Opponent detected - maximum attack
    if (irReadings[0]) {  // Front
      setMotorSpeeds(MAX_MOTOR_SPEED, MAX_MOTOR_SPEED);  // Full forward
    } else if (irReadings[1]) {  // Left
      setMotorSpeeds(FAST_SPEED, MAX_MOTOR_SPEED);  // Turn right
    } else if (irReadings[2]) {  // Right
      setMotorSpeeds(MAX_MOTOR_SPEED, FAST_SPEED);  // Turn left
    } else {
      setMotorSpeeds(MAX_MOTOR_SPEED, MAX_MOTOR_SPEED);  // Full forward
    }
  } else {
    // No opponent - search aggressively
    setMotorSpeeds(FAST_SPEED, -FAST_SPEED);  // Fast rotation
  }
}

int getStrongestIRSensor() {
  // Return first detected sensor (priority order: Front, Left, Right, Back, Front Left)
  if (irReadings[0]) return 0;  // Front
  if (irReadings[1]) return 1;  // Left
  if (irReadings[2]) return 2;  // Right
  if (irReadings[3]) return 3;  // Back
  if (irReadings[4]) return 4;  // Front Left
  return 0;  // Default to front
}

void setMotorSpeeds(int left, int right) {
  leftMotorSpeed = left;   // Controls both left motors
  rightMotorSpeed = right; // Controls both right motors
  
  // Set motor directions and speeds (4 motors - 2 pairs)
  setMotor(MOTOR_LEFT_PWM, MOTOR_LEFT_DIR, left);   // Both left motors
  setMotor(MOTOR_RIGHT_PWM, MOTOR_RIGHT_DIR, right); // Both right motors
}

void setMotor(int pwmPin, int dirPin, int speed) {
  if (speed > 0) {
    digitalWrite(dirPin, HIGH);
    analogWrite(pwmPin, speed);
  } else if (speed < 0) {
    digitalWrite(dirPin, LOW);
    analogWrite(pwmPin, -speed);
  } else {
    digitalWrite(dirPin, LOW);
    analogWrite(pwmPin, 0);
  }
}

void stopAllMotors() {
  setMotorSpeeds(0, 0);
}

void printStatus() {
  Serial.print("State: ");
  Serial.print(getStateName(currentState));
  Serial.print(" IR:");
  for (int i = 0; i < 5; i++) {
    Serial.print(irReadings[i] ? "1" : "0");
  }
  Serial.print(" Edge:");
  for (int i = 0; i < 4; i++) {
    Serial.print(edgeReadings[i] > 0.7 ? "1" : "0");
  }
  Serial.print(" Gyro:");
  Serial.print(gyroZ, 0);
  Serial.print(" L:");
  Serial.print(leftMotorSpeed);
  Serial.print(" R:");
  Serial.println(rightMotorSpeed);
}

String getStateName(RobotState state) {
  switch (state) {
    case SEARCH_PATTERN: return "SEARCH";
    case AGGRESSIVE_ATTACK: return "ATTACK";
    case TACTICAL_POSITIONING: return "POSITION";
    case COUNTER_ATTACK: return "COUNTER";
    case EMERGENCY_RETREAT: return "RETREAT";
    case EDGE_AVOIDANCE: return "EDGE_AVOID";
    case STABILIZE: return "STABILIZE";
    case DEFENSIVE_GUARD: return "DEFEND";
    case RING_CENTER_CONTROL: return "CENTER";
    case OPPONENT_PUSH_BACK: return "PUSH_BACK";
    case MATCH_END_RUSH: return "FINAL_RUSH";
    default: return "UNKNOWN";
  }
}

void checkSerialCommands() {
  if (Serial.available()) {
    char command = Serial.read();
    Serial.read();  // Clear buffer
    
    if (command == 't' || command == 'T') {
      Serial.println("🧪 TEST MODE - Running sensor tests...");
      runSensorTests();
    } else if (command == 'h' || command == 'H') {
      printHelp();
    } else {
      Serial.println("💡 Commands: 't' = test, 'h' = help");
    }
  }
}

void runSensorTests() {
  Serial.println("Testing IR sensors...");
  Serial.print("Front: "); Serial.println(digitalRead(IR_FRONT) ? "OPPONENT" : "CLEAR");
  Serial.print("Left: "); Serial.println(digitalRead(IR_LEFT) ? "OPPONENT" : "CLEAR");
  Serial.print("Right: "); Serial.println(digitalRead(IR_RIGHT) ? "OPPONENT" : "CLEAR");
  Serial.print("Front Left: "); Serial.println(digitalRead(IR_FRONT_LEFT) ? "OPPONENT" : "CLEAR");
  
  Serial.println("Testing edge sensors...");
  Serial.print("FL: "); Serial.print(analogRead(EDGE_FRONT_LEFT)); Serial.println(analogRead(EDGE_FRONT_LEFT) > 700 ? " DANGER" : " SAFE");
  Serial.print("FR: "); Serial.print(analogRead(EDGE_FRONT_RIGHT)); Serial.println(analogRead(EDGE_FRONT_RIGHT) > 700 ? " DANGER" : " SAFE");
  Serial.print("BL: "); Serial.print(analogRead(EDGE_BACK_LEFT)); Serial.println(analogRead(EDGE_BACK_LEFT) > 700 ? " DANGER" : " SAFE");
  Serial.print("BR: "); Serial.print(analogRead(EDGE_BACK_RIGHT)); Serial.println(analogRead(EDGE_BACK_RIGHT) > 700 ? " DANGER" : " SAFE");
  
  Serial.println("Testing motors...");
  setMotorSpeeds(NORMAL_SPEED, 0);
  delay(500);
  setMotorSpeeds(0, 0);
  delay(200);
  
  setMotorSpeeds(0, NORMAL_SPEED);
  delay(500);
  setMotorSpeeds(0, 0);
  delay(200);
  
  setMotorSpeeds(FAST_SPEED, FAST_SPEED);
  delay(500);
  setMotorSpeeds(0, 0);
  
  Serial.println("Tests complete!");
}

// === IMU INITIALIZATION AND CALIBRATION ===
// IMU functions removed

void printHelp() {
  Serial.println("SUMO ROBOT HELP");
  Serial.println("Commands: 't' = test, 'h' = help");
  Serial.println("IR: D1,D4,D12,A0 (4 sensors)");
  Serial.println("Edge: A1-A4 (corners)");
  Serial.println("Motors: L(D9,D5) R(D10,D13)");
  Serial.println("States: SEARCH, ATTACK, POSITION, COUNTER, RETREAT, DEFEND, CENTER, PUSH_BACK");
}
