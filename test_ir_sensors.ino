/*
 * IR Sensors Test Code
 * Tests all 5 digital IR sensors individually
 * 
 * IR Sensor Pins:
 * - Front IR: D12
 * - Left IR: D1  
 * - Right IR: D4
 * - Back IR: D14
 * - Front-Left IR: A0 (digital)
 */

// IR Sensor Pins
const int FRONT_IR = 12;
const int LEFT_IR = 1;
const int RIGHT_IR = 4;
const int BACK_IR = 14;
const int FRONT_LEFT_IR = A0;

// Test variables
unsigned long lastTest = 0;
int testCount = 0;

void setup() {
  Serial.begin(9600);
  Serial.println("=== IR SENSORS TEST ===");
  Serial.println("Testing 5 digital IR sensors...");
  Serial.println();
  
  // Configure IR sensor pins as INPUT
  pinMode(FRONT_IR, INPUT);
  pinMode(LEFT_IR, INPUT);
  pinMode(RIGHT_IR, INPUT);
  pinMode(BACK_IR, INPUT);
  pinMode(FRONT_LEFT_IR, INPUT);
  
  Serial.println("IR Sensors initialized!");
  Serial.println("Reading sensors every 500ms...");
  Serial.println();
}

void loop() {
  if (millis() - lastTest >= 500) {
    lastTest = millis();
    testCount++;
    
    // Read all IR sensors
    int frontIR = digitalRead(FRONT_IR);
    int leftIR = digitalRead(LEFT_IR);
    int rightIR = digitalRead(RIGHT_IR);
    int backIR = digitalRead(BACK_IR);
    int frontLeftIR = digitalRead(FRONT_LEFT_IR);
    
    // Display results
    Serial.print("Test #");
    Serial.print(testCount);
    Serial.println(" - IR Sensor Readings:");
    
    Serial.print("  Front IR (D12): ");
    Serial.print(frontIR);
    Serial.println(frontIR ? " - OPPONENT DETECTED!" : " - Clear");
    
    Serial.print("  Left IR (D1): ");
    Serial.print(leftIR);
    Serial.println(leftIR ? " - OPPONENT DETECTED!" : " - Clear");
    
    Serial.print("  Right IR (D4): ");
    Serial.print(rightIR);
    Serial.println(rightIR ? " - OPPONENT DETECTED!" : " - Clear");
    
    Serial.print("  Back IR (D14): ");
    Serial.print(backIR);
    Serial.println(backIR ? " - OPPONENT DETECTED!" : " - Clear");
    
    Serial.print("  Front-Left IR (A0): ");
    Serial.print(frontLeftIR);
    Serial.println(frontLeftIR ? " - OPPONENT DETECTED!" : " - Clear");
    
    // Summary
    int totalDetections = frontIR + leftIR + rightIR + backIR + frontLeftIR;
    Serial.print("  Total Detections: ");
    Serial.println(totalDetections);
    
    if (totalDetections > 0) {
      Serial.println("  >>> OPPONENT DETECTED! <<<");
    } else {
      Serial.println("  >>> ALL CLEAR <<<");
    }
    
    Serial.println("----------------------------------------");
    Serial.println();
  }
}






