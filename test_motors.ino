/*
 * Motors Test Code
 * Tests both motor pairs individually
 * 
 * Motor Pins:
 * - Left Motors: PWM=D9, DIR=D5
 * - Right Motors: PWM=D10, DIR=D13
 */

// Motor Pins
const int LEFT_PWM = 9;
const int LEFT_DIR = 5;
const int RIGHT_PWM = 10;
const int RIGHT_DIR = 13;

// Test variables
unsigned long lastTest = 0;
int testCount = 0;
int currentTest = 0;
const int MAX_TESTS = 6;

void setup() {
  Serial.begin(9600);
  Serial.println("=== MOTORS TEST ===");
  Serial.println("Testing 2 motor pairs...");
  Serial.println();
  
  // Configure motor pins
  pinMode(LEFT_PWM, OUTPUT);
  pinMode(LEFT_DIR, OUTPUT);
  pinMode(RIGHT_PWM, OUTPUT);
  pinMode(RIGHT_DIR, OUTPUT);
  
  // Stop all motors initially
  stopMotors();
  
  Serial.println("Motors initialized!");
  Serial.println("Starting motor tests...");
  Serial.println();
}

void loop() {
  if (millis() - lastTest >= 2000) {  // 2 seconds per test
    lastTest = millis();
    testCount++;
    
    if (testCount % 2 == 1) {
      // Odd tests - run motor test
      currentTest = (testCount + 1) / 2;
      runMotorTest(currentTest);
    } else {
      // Even tests - stop motors
      stopMotors();
      Serial.println("Motors stopped - waiting...");
      Serial.println("----------------------------------------");
      Serial.println();
    }
  }
}

void runMotorTest(int test) {
  Serial.print("Test #");
  Serial.print(test);
  Serial.print(" - ");
  
  switch(test) {
    case 1:
      Serial.println("LEFT MOTORS FORWARD");
      moveLeftMotors(200, HIGH);  // Forward
      moveRightMotors(0, HIGH);   // Stop
      break;
      
    case 2:
      Serial.println("RIGHT MOTORS FORWARD");
      moveLeftMotors(0, HIGH);    // Stop
      moveRightMotors(200, HIGH); // Forward
      break;
      
    case 3:
      Serial.println("BOTH MOTORS FORWARD");
      moveLeftMotors(200, HIGH);  // Forward
      moveRightMotors(200, HIGH); // Forward
      break;
      
    case 4:
      Serial.println("LEFT MOTORS BACKWARD");
      moveLeftMotors(200, LOW);   // Backward
      moveRightMotors(0, HIGH);   // Stop
      break;
      
    case 5:
      Serial.println("RIGHT MOTORS BACKWARD");
      moveLeftMotors(0, HIGH);    // Stop
      moveRightMotors(200, LOW);  // Backward
      break;
      
    case 6:
      Serial.println("BOTH MOTORS BACKWARD");
      moveLeftMotors(200, LOW);   // Backward
      moveRightMotors(200, LOW);  // Backward
      break;
      
    default:
      Serial.println("ALL TESTS COMPLETE!");
      stopMotors();
      return;
  }
  
  Serial.println("Motors running for 2 seconds...");
}

void moveLeftMotors(int speed, int direction) {
  digitalWrite(LEFT_DIR, direction);
  analogWrite(LEFT_PWM, speed);
}

void moveRightMotors(int speed, int direction) {
  digitalWrite(RIGHT_DIR, direction);
  analogWrite(RIGHT_PWM, speed);
}

void stopMotors() {
  analogWrite(LEFT_PWM, 0);
  analogWrite(RIGHT_PWM, 0);
}






