/*
 * Edge Sensors Test Code
 * Tests all 4 analog corner edge sensors individually
 * 
 * Edge Sensor Pins (Analog):
 * - Front-Left Corner: A1
 * - Front-Right Corner: A2
 * - Back-Left Corner: A4
 * - Back-Right Corner: A5
 * 
 * Note: White = Danger (high value), Black = Safe (low value)
 */

// Edge Sensor Pins
const int FRONT_LEFT_EDGE = A1;
const int FRONT_RIGHT_EDGE = A2;
const int BACK_LEFT_EDGE = A4;
const int BACK_RIGHT_EDGE = A5;

// Edge detection threshold
const float EDGE_THRESHOLD = 0.7;  // Above this = white/danger

// Test variables
unsigned long lastTest = 0;
int testCount = 0;

void setup() {
  Serial.begin(9600);
  Serial.println("=== EDGE SENSORS TEST ===");
  Serial.println("Testing 4 analog corner edge sensors...");
  Serial.println();
  
  // Configure edge sensor pins as INPUT (analog)
  pinMode(FRONT_LEFT_EDGE, INPUT);
  pinMode(FRONT_RIGHT_EDGE, INPUT);
  pinMode(BACK_LEFT_EDGE, INPUT);
  pinMode(BACK_RIGHT_EDGE, INPUT);
  
  Serial.println("Edge Sensors initialized!");
  Serial.println("Reading sensors every 500ms...");
  Serial.println("White = Danger, Black = Safe");
  Serial.println();
}

void loop() {
  if (millis() - lastTest >= 500) {
    lastTest = millis();
    testCount++;
    
    // Read all edge sensors (0.0 to 1.0)
    float frontLeftEdge = analogRead(FRONT_LEFT_EDGE) / 1023.0;
    float frontRightEdge = analogRead(FRONT_RIGHT_EDGE) / 1023.0;
    float backLeftEdge = analogRead(BACK_LEFT_EDGE) / 1023.0;
    float backRightEdge = analogRead(BACK_RIGHT_EDGE) / 1023.0;
    
    // Display results
    Serial.print("Test #");
    Serial.print(testCount);
    Serial.println(" - Edge Sensor Readings:");
    
    Serial.print("  Front-Left Corner (A1): ");
    Serial.print(frontLeftEdge, 3);
    Serial.print(" - ");
    Serial.println(frontLeftEdge > EDGE_THRESHOLD ? "WHITE - DANGER!" : "BLACK - Safe");
    
    Serial.print("  Front-Right Corner (A2): ");
    Serial.print(frontRightEdge, 3);
    Serial.print(" - ");
    Serial.println(frontRightEdge > EDGE_THRESHOLD ? "WHITE - DANGER!" : "BLACK - Safe");
    
    Serial.print("  Back-Left Corner (A4): ");
    Serial.print(backLeftEdge, 3);
    Serial.print(" - ");
    Serial.println(backLeftEdge > EDGE_THRESHOLD ? "WHITE - DANGER!" : "BLACK - Safe");
    
    Serial.print("  Back-Right Corner (A5): ");
    Serial.print(backRightEdge, 3);
    Serial.print(" - ");
    Serial.println(backRightEdge > EDGE_THRESHOLD ? "WHITE - DANGER!" : "BLACK - Safe");
    
    // Summary
    int dangerCount = 0;
    if (frontLeftEdge > EDGE_THRESHOLD) dangerCount++;
    if (frontRightEdge > EDGE_THRESHOLD) dangerCount++;
    if (backLeftEdge > EDGE_THRESHOLD) dangerCount++;
    if (backRightEdge > EDGE_THRESHOLD) dangerCount++;
    
    Serial.print("  Danger Count: ");
    Serial.println(dangerCount);
    
    if (dangerCount > 0) {
      Serial.println("  >>> EDGE DANGER DETECTED! <<<");
      Serial.println("  >>> MOVE AWAY FROM EDGE! <<<");
    } else {
      Serial.println("  >>> ALL EDGES SAFE <<<");
    }
    
    Serial.println("----------------------------------------");
    Serial.println();
  }
}






