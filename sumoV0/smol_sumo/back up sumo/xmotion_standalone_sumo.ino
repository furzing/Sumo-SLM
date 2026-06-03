/*
 * XMotion Standalone Sumo Robot
 * Pure sensor-based logic without ESP32 or AI
 * Designed for XMotion Mega V2 with 5 IR sensors + 4 edge sensors + IMU
 */

#include <Wire.h>
#include <MPU6050.h>

// === SENSOR PINS ===
// IR Sensors (5 total) - Digital
#define IR_FRONT       12    // Front IR
#define IR_LEFT         1    // Left IR  
#define IR_RIGHT        4    // Right IR
#define IR_BACK        14    // Back IR
#define IR_FRONT_LEFT   0   // Front Left IR (5th sensor)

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
MPU6050 mpu;
int16_t ax, ay, az, gx, gy, gz;  // Raw IMU readings
float gyroZ = 0;
float accelX = 0;
float accelY = 0;

// IR Sensor readings (Digital)
bool irReadings[5] = {false, false, false, false, false};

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
  STABILIZE
};

RobotState currentState = SEARCH_PATTERN;
unsigned long lastStateChange = 0;
unsigned long matchStartTime = 0;
bool matchStarted = false;

// Motor speeds (4 motors - 2 pairs)
int leftMotorSpeed = 0;   // Controls both left motors
int rightMotorSpeed = 0;  // Controls both right motors

void setup() {
  Serial.begin(115200);
  Serial.println("🤖 XMotion Standalone Sumo Robot Starting...");
  
  // Initialize I2C for IMU
  Wire.begin();
  if (mpu.initialize()) {
    Serial.println("✅ MPU6050 initialized successfully");
  } else {
    Serial.println("⚠️ MPU6050 not found - continuing without IMU");
  }
  
  // Initialize motor pins (4 motors - 2 pairs)
  pinMode(MOTOR_LEFT_PWM, OUTPUT);   // Left side PWM (both left motors)
  pinMode(MOTOR_LEFT_DIR, OUTPUT);   // Left side Direction (both left motors)
  pinMode(MOTOR_RIGHT_PWM, OUTPUT);  // Right side PWM (both right motors)
  pinMode(MOTOR_RIGHT_DIR, OUTPUT);  // Right side Direction (both right motors)
  
  // Initialize IR sensor pins (Digital)
  pinMode(IR_FRONT, INPUT);
  pinMode(IR_LEFT, INPUT);
  pinMode(IR_RIGHT, INPUT);
  pinMode(IR_BACK, INPUT);
  pinMode(IR_FRONT_LEFT, INPUT);
  
  // Stop all motors initially
  stopAllMotors();
  
  Serial.println("✅ XMotion Sumo Robot Ready!");
  Serial.println("🏁 AUTONOMOUS MODE - Robot will start automatically!");
  Serial.println("💡 Type 't' for test mode, 'h' for help");
  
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
  irReadings[2] = digitalRead(IR_RIGHT);         // Right
  irReadings[3] = digitalRead(IR_BACK);          // Back
  irReadings[4] = digitalRead(IR_FRONT_LEFT);   // Front Left
  
  // Read edge sensors (Analog - white = danger, black = safe)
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
  
  // Read IMU data (with error checking)
  if (mpu.testConnection()) {
    mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);
    gyroZ = gz / 131.0;  // Convert to degrees/second
    accelX = ax / 16384.0;  // Convert to g
    accelY = ay / 16384.0;
  } else {
    // IMU not available - use default values
    gyroZ = 0;
    accelX = 0;
    accelY = 0;
  }
}

void makeDecision() {
  RobotState newState = currentState;
  
  // Priority 1: Robot stability (highest priority)
  if (abs(gyroZ) > 100) {
    newState = STABILIZE;
  }
  // Priority 2: Edge detection
  else if (edgeDetected) {
    newState = EMERGENCY_RETREAT;
  }
  // Priority 3: Opponent detection
  else if (isOpponentDetected()) {
    if (isOpponentBehind()) {
      newState = COUNTER_ATTACK;
    }
    else if (isBeingPushed()) {
      newState = TACTICAL_POSITIONING;
    }
    else if (isCloseOpponent()) {
      newState = AGGRESSIVE_ATTACK;
    }
    else {
      newState = TACTICAL_POSITIONING;
    }
  }
  // Priority 4: No opponent
  else {
    newState = SEARCH_PATTERN;
  }
  
  // Change state if needed
  if (newState != currentState) {
    currentState = newState;
    lastStateChange = millis();
    Serial.print("🔄 State changed to: ");
    Serial.println(getStateName(currentState));
  }
}

bool isOpponentDetected() {
  for (int i = 0; i < 5; i++) {
    if (irReadings[i]) {
      return true;
    }
  }
  return false;
}

bool isOpponentBehind() {
  return irReadings[3];  // Back sensor
}

bool isBeingPushed() {
  return accelX > 0.5;  // Being pushed back
}

bool isCloseOpponent() {
  // Count how many IR sensors are detecting opponent
  int count = 0;
  for (int i = 0; i < 5; i++) {
    if (irReadings[i]) count++;
  }
  return count >= 2;  // Multiple sensors = close opponent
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
  }
}

void executeSearchPattern() {
  // Rotate to search for opponent
  setMotorSpeeds(150, -150);
}

void executeAggressiveAttack() {
  // Smart directional attack based on opponent position
  if (irReadings[0]) {  // Front
    setMotorSpeeds(255, 255);  // Forward attack
  }
  else if (irReadings[1]) {  // Left
    setMotorSpeeds(200, 255);  // Turn right to face opponent
  }
  else if (irReadings[2]) {  // Right
    setMotorSpeeds(255, 200);  // Turn left to face opponent
  }
  else if (irReadings[4]) {  // Front Left
    setMotorSpeeds(240, 255);  // Slight right turn
  }
  else {  // Default forward attack
    setMotorSpeeds(255, 255);
  }
}

void executeTacticalPositioning() {
  // Smart positioning against stronger opponents
  if (isBeingPushed()) {
    // Turn away to get behind opponent
    if (irReadings[0] || irReadings[4]) {  // Front or Front Left
      setMotorSpeeds(-200, 200);  // Sharp right turn
    }
    else if (irReadings[1]) {  // Left
      setMotorSpeeds(200, -200);  // Sharp left turn
    }
    else if (irReadings[2]) {  // Right
      setMotorSpeeds(-200, 200);  // Sharp right turn
    }
    else {
      setMotorSpeeds(-180, 180);  // Default turn
    }
  } else {
    // Normal positioning
    setMotorSpeeds(200, 200);
  }
}

void executeCounterAttack() {
  // Sharp counter attack when opponent is behind
  setMotorSpeeds(255, 255);
}

void executeEmergencyRetreat() {
  // Emergency retreat from corner edges
  // Corner sensors: [front_left, front_right, back_left, back_right]
  
  if (edgeReadings[0] > edgeThreshold && edgeReadings[1] > edgeThreshold) {
    // Both front corners - move backward
    setMotorSpeeds(-255, -255);
  }
  else if (edgeReadings[2] > edgeThreshold && edgeReadings[3] > edgeThreshold) {
    // Both back corners - move forward
    setMotorSpeeds(255, 255);
  }
  else if (edgeReadings[0] > edgeThreshold) {  // Front-left corner
    setMotorSpeeds(-200, -255);  // Backward with right turn
  }
  else if (edgeReadings[1] > edgeThreshold) {  // Front-right corner
    setMotorSpeeds(-255, -200);  // Backward with left turn
  }
  else if (edgeReadings[2] > edgeThreshold) {  // Back-left corner
    setMotorSpeeds(255, 200);  // Forward with right turn
  }
  else if (edgeReadings[3] > edgeThreshold) {  // Back-right corner
    setMotorSpeeds(200, 255);  // Forward with left turn
  }
  else {
    setMotorSpeeds(0, 0);  // Stop
  }
}

void executeEdgeAvoidance() {
  // Sharp edge avoidance when opponent is behind and edge is nearby
  // Corner sensors: [front_left, front_right, back_left, back_right]
  
  if (edgeReadings[0] > edgeThreshold || edgeReadings[1] > edgeThreshold) {
    // Front corners detected - move backward with turn
    if (edgeReadings[0] > edgeThreshold) {  // Front-left corner
      setMotorSpeeds(-200, -255);  // Backward with right turn
    } else {  // Front-right corner
      setMotorSpeeds(-255, -200);  // Backward with left turn
    }
  }
  else if (edgeReadings[2] > edgeThreshold || edgeReadings[3] > edgeThreshold) {
    // Back corners detected - move forward with turn
    if (edgeReadings[2] > edgeThreshold) {  // Back-left corner
      setMotorSpeeds(255, 200);  // Forward with right turn
    } else {  // Back-right corner
      setMotorSpeeds(200, 255);  // Forward with left turn
    }
  }
  else {
    setMotorSpeeds(255, 255);  // Forward attack
  }
}

void executeStabilize() {
  // Stop and stabilize
  setMotorSpeeds(0, 0);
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
  Serial.print("🤖 State: ");
  Serial.print(getStateName(currentState));
  Serial.print(" | IR: [");
  for (int i = 0; i < 5; i++) {
    Serial.print(irReadings[i] ? "1" : "0");
    if (i < 4) Serial.print(", ");
  }
  Serial.print("] | Edge: [");
  for (int i = 0; i < 4; i++) {
    Serial.print(edgeReadings[i], 2);
    if (i < 3) Serial.print(", ");
  }
  Serial.print("] | Gyro: ");
  Serial.print(gyroZ, 1);
  Serial.print(" | Accel: ");
  Serial.print(accelX, 2);
  Serial.print(" | Motors: L");
  Serial.print(leftMotorSpeed);
  Serial.print(" R");
  Serial.print(rightMotorSpeed);
  Serial.print(" (4 motors - 2 pairs)");
  Serial.println();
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
  Serial.println("🔍 Testing IR sensors (Digital)...");
  Serial.print("Front: "); Serial.println(digitalRead(IR_FRONT) ? "OPPONENT" : "CLEAR");
  Serial.print("Left: "); Serial.println(digitalRead(IR_LEFT) ? "OPPONENT" : "CLEAR");
  Serial.print("Right: "); Serial.println(digitalRead(IR_RIGHT) ? "OPPONENT" : "CLEAR");
  Serial.print("Back: "); Serial.println(digitalRead(IR_BACK) ? "OPPONENT" : "CLEAR");
  Serial.print("Front Left: "); Serial.println(digitalRead(IR_FRONT_LEFT) ? "OPPONENT" : "CLEAR");
  
  Serial.println("🔍 Testing edge sensors (Analog - Corner placement)...");
  Serial.print("Front-Left: "); Serial.print(analogRead(EDGE_FRONT_LEFT)); Serial.println(analogRead(EDGE_FRONT_LEFT) > 700 ? " (WHITE=DANGER)" : " (BLACK=SAFE)");
  Serial.print("Front-Right: "); Serial.print(analogRead(EDGE_FRONT_RIGHT)); Serial.println(analogRead(EDGE_FRONT_RIGHT) > 700 ? " (WHITE=DANGER)" : " (BLACK=SAFE)");
  Serial.print("Back-Left: "); Serial.print(analogRead(EDGE_BACK_LEFT)); Serial.println(analogRead(EDGE_BACK_LEFT) > 700 ? " (WHITE=DANGER)" : " (BLACK=SAFE)");
  Serial.print("Back-Right: "); Serial.print(analogRead(EDGE_BACK_RIGHT)); Serial.println(analogRead(EDGE_BACK_RIGHT) > 700 ? " (WHITE=DANGER)" : " (BLACK=SAFE)");
  
  Serial.println("🔍 Testing motors...");
  Serial.println("Testing Left motors...");
  setMotorSpeeds(100, 0);
  delay(500);
  setMotorSpeeds(0, 0);
  delay(200);
  
  Serial.println("Testing Right motors...");
  setMotorSpeeds(0, 100);
  delay(500);
  setMotorSpeeds(0, 0);
  delay(200);
  
  Serial.println("Testing both motors forward...");
  setMotorSpeeds(150, 150);
  delay(500);
  setMotorSpeeds(0, 0);
  delay(200);
  
  Serial.println("Testing both motors backward...");
  setMotorSpeeds(-150, -150);
  delay(500);
  setMotorSpeeds(0, 0);
  
  Serial.println("✅ Sensor tests completed!");
  Serial.println("🤖 Robot continues autonomous operation...");
}

void printHelp() {
  Serial.println("\n📖 XMOTION STANDALONE SUMO ROBOT HELP");
  Serial.println("=====================================");
  Serial.println("🎯 Commands:");
  Serial.println("   't' - Test sensors and motors");
  Serial.println("   'h' - Show this help");
  Serial.println();
  Serial.println("🔧 Pin Assignments:");
  Serial.println("   IR Sensors: D1,D4,D12,D14,A0 (Digital)");
  Serial.println("   Edge Sensors: A1-A4 (Analog - Corner placement)");
  Serial.println("     A1=Front-Left, A2=Front-Right, A3=Back-Left, A4=Back-Right");
  Serial.println("   Motors: Left(D9,D5) Right(D10,D13) (4 motors - 2 pairs)");
  Serial.println("   IMU: SDA/SCL (I2C)");
  Serial.println();
  Serial.println("🤖 Robot States:");
  Serial.println("   SEARCH - Looking for opponent");
  Serial.println("   ATTACK - Aggressive attack");
  Serial.println("   POSITION - Tactical positioning");
  Serial.println("   COUNTER - Counter attack");
  Serial.println("   RETREAT - Emergency retreat");
  Serial.println("   STABILIZE - Robot stabilization");
  Serial.println();
}
