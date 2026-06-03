/*
 * IMU (MPU6050) Test Code
 * Tests gyroscope and accelerometer readings
 */

#include <Wire.h>
#include <MPU6050.h>

MPU6050 mpu;

// IMU variables
float gyroZ = 0;
float accelX = 0;
float accelY = 0;

// Calibration variables
float gyroOffset = 0;
float accelOffsetX = 0;
float accelOffsetY = 0;

// Test variables
unsigned long lastTest = 0;
int testCount = 0;
bool imuInitialized = false;
bool imuCalibrated = false;

void setup() {
  Serial.begin(9600);
  Serial.println("=== IMU (MPU6050) TEST ===");
  Serial.println("Testing gyroscope and accelerometer...");
  Serial.println();
  
  // Initialize I2C
  Wire.begin();
  Wire.setClock(400000);
  
  // Initialize IMU
  if (initializeIMU()) {
    Serial.println("IMU initialized successfully!");
    calibrateIMU();
    Serial.println("IMU calibrated!");
    imuInitialized = true;
    imuCalibrated = true;
  } else {
    Serial.println("IMU initialization failed!");
    Serial.println("Check wiring: SDA=A4, SCL=A5");
  }
  
  Serial.println();
  Serial.println("Reading IMU every 500ms...");
  Serial.println();
}

void loop() {
  if (millis() - lastTest >= 500) {
    lastTest = millis();
    testCount++;
    
    if (imuInitialized && imuCalibrated) {
      readIMU();
      displayIMUData();
    } else {
      Serial.print("Test #");
      Serial.print(testCount);
      Serial.println(" - IMU not available");
      Serial.println("----------------------------------------");
      Serial.println();
    }
  }
}

bool initializeIMU() {
  mpu.initialize();
  return mpu.testConnection();
}

void calibrateIMU() {
  Serial.println("Calibrating IMU...");
  
  const int calibrationSamples = 500;
  float gyroSum = 0;
  float accelXSum = 0;
  float accelYSum = 0;
  
  for (int i = 0; i < calibrationSamples; i++) {
    int16_t ax, ay, az, gx, gy, gz;
    mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);
    
    gyroSum += gz;
    accelXSum += ax;
    accelYSum += ay;
    
    delay(10);
  }
  
  gyroOffset = gyroSum / calibrationSamples;
  accelOffsetX = accelXSum / calibrationSamples;
  accelOffsetY = accelYSum / calibrationSamples;
  
  Serial.println("Calibration complete!");
}

void readIMU() {
  if (mpu.testConnection()) {
    int16_t ax, ay, az, gx, gy, gz;
    mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);
    
    // Apply calibration and convert to meaningful units
    gyroZ = (gz - gyroOffset) / 131.0;  // degrees/second
    accelX = (ax - accelOffsetX) / 16384.0;  // g
    accelY = (ay - accelOffsetY) / 16384.0;  // g
  }
}

void displayIMUData() {
  Serial.print("Test #");
  Serial.print(testCount);
  Serial.println(" - IMU Readings:");
  
  Serial.print("  Gyro Z: ");
  Serial.print(gyroZ, 2);
  Serial.println(" deg/s");
  
  Serial.print("  Accel X: ");
  Serial.print(accelX, 3);
  Serial.println(" g");
  
  Serial.print("  Accel Y: ");
  Serial.print(accelY, 3);
  Serial.println(" g");
  
  // Interpret readings
  Serial.println("  Interpretation:");
  
  if (abs(gyroZ) > 10) {
    Serial.print("    >>> ROTATING: ");
    Serial.print(gyroZ > 0 ? "CLOCKWISE" : "COUNTER-CLOCKWISE");
    Serial.println(" <<<");
  } else {
    Serial.println("    >>> STABLE <<<");
  }
  
  if (abs(accelX) > 0.5) {
    Serial.print("    >>> PUSHED: ");
    Serial.print(accelX > 0 ? "FORWARD" : "BACKWARD");
    Serial.println(" <<<");
  }
  
  if (abs(accelY) > 0.5) {
    Serial.print("    >>> TILTED: ");
    Serial.print(accelY > 0 ? "LEFT" : "RIGHT");
    Serial.println(" <<<");
  }
  
  Serial.println("----------------------------------------");
  Serial.println();
}






