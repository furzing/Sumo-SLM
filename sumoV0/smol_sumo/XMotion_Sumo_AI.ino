/*
 * XMotion Sumo Robot AI - Arduino Interface
 * Hardware interface for SmolLM-135M AI system
 * 
 * Features:
 * - 4 IR sensors for opponent detection
 * - 4 Edge sensors for ring boundary detection
 * - IMU for robot orientation
 * - Motor control for movement
 * - Serial communication with AI server
 */

#include <Wire.h>
#include <MPU6050.h>

// Pin definitions
const int IR_PINS[4] = {A0, A1, A2, A3};        // IR sensors: front, left, right, back
const int EDGE_PINS[4] = {A4, A5, A6, A7};      // Edge sensors: front, left, right, back
const int MOTOR_LEFT_PIN1 = 2;                   // Left motor direction 1
const int MOTOR_LEFT_PIN2 = 3;                   // Left motor direction 2
const int MOTOR_LEFT_PWM = 5;                    // Left motor speed
const int MOTOR_RIGHT_PIN1 = 4;                  // Right motor direction 1
const int MOTOR_RIGHT_PIN2 = 7;                  // Right motor direction 2
const int MOTOR_RIGHT_PWM = 6;                   // Right motor speed
const int LED_PIN = 13;                          // Status LED

// IMU sensor
MPU6050 mpu;

// Sensor data
float ir_sensors[4] = {0.0, 0.0, 0.0, 0.0};
float edge_sensors[4] = {0.0, 0.0, 0.0, 0.0};
float gyro_z = 0.0;
float accel_x = 0.0;
float accel_y = 0.0;
unsigned long match_time = 0;
unsigned long last_update = 0;

// Motor control
int left_motor_speed = 0;
int right_motor_speed = 0;
unsigned long motor_duration = 0;
unsigned long motor_start_time = 0;
bool motor_running = false;

// Communication
String input_buffer = "";
bool new_command = false;

void setup() {
  // Initialize serial communication
  Serial.begin(115200);
  Serial.println("XMotion Sumo Robot AI - Starting...");
  
  // Initialize pins
  pinMode(LED_PIN, OUTPUT);
  
  // Motor pins
  pinMode(MOTOR_LEFT_PIN1, OUTPUT);
  pinMode(MOTOR_LEFT_PIN2, OUTPUT);
  pinMode(MOTOR_LEFT_PWM, OUTPUT);
  pinMode(MOTOR_RIGHT_PIN1, OUTPUT);
  pinMode(MOTOR_RIGHT_PIN2, OUTPUT);
  pinMode(MOTOR_RIGHT_PWM, OUTPUT);
  
  // Initialize IMU
  Wire.begin();
  mpu.initialize();
  
  // Check IMU connection
  if (mpu.testConnection()) {
    Serial.println("IMU connected successfully");
  } else {
    Serial.println("IMU connection failed");
  }
  
  // Calibrate IMU
  calibrate_imu();
  
  // Initialize sensors
  read_sensors();
  
  Serial.println("XMotion Robot AI Ready!");
  digitalWrite(LED_PIN, HIGH);
}

void loop() {
  // Update match time
  match_time = millis() / 1000.0;
  
  // Read sensors
  read_sensors();
  
  // Handle motor control
  handle_motor_control();
  
  // Handle serial communication
  handle_serial_communication();
  
  // Send sensor data to AI server
  send_sensor_data();
  
  // Small delay for stability
  delay(10);
}

void read_sensors() {
  // Read IR sensors (0-1023, convert to 0-1)
  for (int i = 0; i < 4; i++) {
    int raw_value = analogRead(IR_PINS[i]);
    ir_sensors[i] = constrain(raw_value / 1023.0, 0.0, 1.0);
  }
  
  // Read Edge sensors (0-1023, convert to 0-1)
  for (int i = 0; i < 4; i++) {
    int raw_value = analogRead(EDGE_PINS[i]);
    edge_sensors[i] = constrain(raw_value / 1023.0, 0.0, 1.0);
  }
  
  // Read IMU data
  read_imu();
}

void read_imu() {
  // Read accelerometer and gyroscope
  int16_t ax, ay, az, gx, gy, gz;
  mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);
  
  // Convert to meaningful units
  accel_x = ax / 16384.0;  // Convert to g
  accel_y = ay / 16384.0;  // Convert to g
  gyro_z = gz / 131.0;    // Convert to degrees/second
}

void calibrate_imu() {
  Serial.println("Calibrating IMU...");
  
  // Simple calibration - take average of first 100 readings
  float ax_sum = 0, ay_sum = 0, gz_sum = 0;
  
  for (int i = 0; i < 100; i++) {
    int16_t ax, ay, az, gx, gy, gz;
    mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);
    
    ax_sum += ax;
    ay_sum += ay;
    gz_sum += gz;
    
    delay(10);
  }
  
  // Store calibration values (could be used for offset correction)
  Serial.println("IMU calibration complete");
}

void handle_motor_control() {
  if (motor_running) {
    // Check if motor duration has expired
    if (millis() - motor_start_time >= motor_duration) {
      stop_motors();
      motor_running = false;
    }
  }
}

void handle_serial_communication() {
  // Read incoming serial data
  while (Serial.available()) {
    char c = Serial.read();
    
    if (c == '\n') {
      // Process complete command
      process_command(input_buffer);
      input_buffer = "";
    } else {
      input_buffer += c;
    }
  }
}

void process_command(String command) {
  // Parse JSON-like command from AI server
  if (command.startsWith("MOTOR:")) {
    // Extract motor command
    int comma1 = command.indexOf(',', 6);
    int comma2 = command.indexOf(',', comma1 + 1);
    int comma3 = command.indexOf(',', comma2 + 1);
    
    if (comma1 > 0 && comma2 > 0 && comma3 > 0) {
      int left = command.substring(6, comma1).toInt();
      int right = command.substring(comma1 + 1, comma2).toInt();
      int duration = command.substring(comma2 + 1, comma3).toInt();
      String strategy = command.substring(comma3 + 1);
      
      // Execute motor command
      execute_motor_command(left, right, duration, strategy);
    }
  }
  else if (command.startsWith("STOP")) {
    stop_motors();
  }
  else if (command.startsWith("STATUS")) {
    send_status();
  }
}

void execute_motor_command(int left, int right, int duration, String strategy) {
  left_motor_speed = constrain(left, -100, 100);
  right_motor_speed = constrain(right, -100, 100);
  motor_duration = duration;
  motor_start_time = millis();
  motor_running = true;
  
  // Set motor directions and speeds
  set_motor_speeds(left_motor_speed, right_motor_speed);
  
  Serial.print("Executing: ");
  Serial.print(strategy);
  Serial.print(" L:");
  Serial.print(left_motor_speed);
  Serial.print(" R:");
  Serial.println(right_motor_speed);
}

void set_motor_speeds(int left, int right) {
  // Left motor control
  if (left > 0) {
    digitalWrite(MOTOR_LEFT_PIN1, HIGH);
    digitalWrite(MOTOR_LEFT_PIN2, LOW);
    analogWrite(MOTOR_LEFT_PWM, map(abs(left), 0, 100, 0, 255));
  } else if (left < 0) {
    digitalWrite(MOTOR_LEFT_PIN1, LOW);
    digitalWrite(MOTOR_LEFT_PIN2, HIGH);
    analogWrite(MOTOR_LEFT_PWM, map(abs(left), 0, 100, 0, 255));
  } else {
    digitalWrite(MOTOR_LEFT_PIN1, LOW);
    digitalWrite(MOTOR_LEFT_PIN2, LOW);
    analogWrite(MOTOR_LEFT_PWM, 0);
  }
  
  // Right motor control
  if (right > 0) {
    digitalWrite(MOTOR_RIGHT_PIN1, HIGH);
    digitalWrite(MOTOR_RIGHT_PIN2, LOW);
    analogWrite(MOTOR_RIGHT_PWM, map(abs(right), 0, 100, 0, 255));
  } else if (right < 0) {
    digitalWrite(MOTOR_RIGHT_PIN1, LOW);
    digitalWrite(MOTOR_RIGHT_PIN2, HIGH);
    analogWrite(MOTOR_RIGHT_PWM, map(abs(right), 0, 100, 0, 255));
  } else {
    digitalWrite(MOTOR_RIGHT_PIN1, LOW);
    digitalWrite(MOTOR_RIGHT_PIN2, LOW);
    analogWrite(MOTOR_RIGHT_PWM, 0);
  }
}

void stop_motors() {
  digitalWrite(MOTOR_LEFT_PIN1, LOW);
  digitalWrite(MOTOR_LEFT_PIN2, LOW);
  analogWrite(MOTOR_LEFT_PWM, 0);
  digitalWrite(MOTOR_RIGHT_PIN1, LOW);
  digitalWrite(MOTOR_RIGHT_PIN2, LOW);
  analogWrite(MOTOR_RIGHT_PWM, 0);
  
  left_motor_speed = 0;
  right_motor_speed = 0;
  motor_running = false;
  
  Serial.println("Motors stopped");
}

void send_sensor_data() {
  // Send sensor data to AI server every 100ms
  if (millis() - last_update >= 100) {
    Serial.print("SENSORS:");
    Serial.print(ir_sensors[0]); Serial.print(",");
    Serial.print(ir_sensors[1]); Serial.print(",");
    Serial.print(ir_sensors[2]); Serial.print(",");
    Serial.print(ir_sensors[3]); Serial.print(",");
    Serial.print(edge_sensors[0]); Serial.print(",");
    Serial.print(edge_sensors[1]); Serial.print(",");
    Serial.print(edge_sensors[2]); Serial.print(",");
    Serial.print(edge_sensors[3]); Serial.print(",");
    Serial.print(gyro_z); Serial.print(",");
    Serial.print(accel_x); Serial.print(",");
    Serial.print(accel_y); Serial.print(",");
    Serial.print(match_time);
    Serial.println();
    
    last_update = millis();
  }
}

void send_status() {
  Serial.print("STATUS:");
  Serial.print("IR[");
  for (int i = 0; i < 4; i++) {
    Serial.print(ir_sensors[i]);
    if (i < 3) Serial.print(",");
  }
  Serial.print("] Edge[");
  for (int i = 0; i < 4; i++) {
    Serial.print(edge_sensors[i]);
    if (i < 3) Serial.print(",");
  }
  Serial.print("] IMU[");
  Serial.print(gyro_z); Serial.print(",");
  Serial.print(accel_x); Serial.print(",");
  Serial.print(accel_y);
  Serial.print("] Time:");
  Serial.print(match_time);
  Serial.print(" Motor[");
  Serial.print(left_motor_speed); Serial.print(",");
  Serial.print(right_motor_speed);
  Serial.println("]");
}

// Emergency stop function
void emergency_stop() {
  stop_motors();
  digitalWrite(LED_PIN, LOW);
  Serial.println("EMERGENCY STOP!");
}

// Test functions for sensor calibration
void test_sensors() {
  Serial.println("=== SENSOR TEST ===");
  
  Serial.print("IR Sensors: ");
  for (int i = 0; i < 4; i++) {
    Serial.print(ir_sensors[i]);
    Serial.print(" ");
  }
  Serial.println();
  
  Serial.print("Edge Sensors: ");
  for (int i = 0; i < 4; i++) {
    Serial.print(edge_sensors[i]);
    Serial.print(" ");
  }
  Serial.println();
  
  Serial.print("IMU - Gyro Z: ");
  Serial.print(gyro_z);
  Serial.print(" Accel X: ");
  Serial.print(accel_x);
  Serial.print(" Accel Y: ");
  Serial.println(accel_y);
  
  Serial.print("Match Time: ");
  Serial.println(match_time);
  Serial.println("================");
}

