/*
 * ESP32 Advanced Sumo Robot Client
 * Handles 5 IR sensors, 4 edge sensors, 4 motors, and IMU
 * Communicates with cloud-based TinyLama AI server
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <HardwareSerial.h>
#include <Wire.h>

// WiFi credentials
const char* ssid = "Wisdow";
const char* password = "Wisdow@2025";

// Cloud server configuration
const char* server_url = "http://192.168.4.72:5000";
const char* decision_endpoint = "/decision";
const char* health_endpoint = "/health";

// Sensor pins
#define IR_SENSOR_COUNT 8
#define EDGE_SENSOR_COUNT 4

// IR Sensor pins (analog)
int irSensorPins[IR_SENSOR_COUNT] = {34, 35, 32, 33, 25, 26, 27, 14};

// Edge sensor pins (digital)
int edgeSensorPins[EDGE_SENSOR_COUNT] = {18, 19, 21, 22};

// IMU (I2C)
#define IMU_SDA 21
#define IMU_SCL 22
#define IMU_ADDRESS 0x68  // MPU6050 default address

// Motor control pins (PWM)
#define MOTOR_FRONT_LEFT_PIN 2
#define MOTOR_FRONT_RIGHT_PIN 4
#define MOTOR_BACK_LEFT_PIN 5
#define MOTOR_BACK_RIGHT_PIN 18

// Communication with XMotion Mega V2
HardwareSerial xmotionSerial(2); // Use UART2

// Timing
unsigned long lastDecisionTime = 0;
const unsigned long DECISION_INTERVAL = 150; // 150ms decision cycle (6.7Hz)
unsigned long lastHealthCheck = 0;
const unsigned long HEALTH_CHECK_INTERVAL = 10000; // 10 seconds

// Robot state
String currentStrategy = "search_pattern";
bool cloudConnected = false;
int failedRequests = 0;
const int MAX_FAILED_REQUESTS = 5;

// Sensor data structures
struct SensorData {
    float irSensors[IR_SENSOR_COUNT];
    int edgeSensors[EDGE_SENSOR_COUNT];
    struct {
        float gyro_x, gyro_y, gyro_z;
        float accel_x, accel_y, accel_z;
        float temp;
    } imu;
    unsigned long timestamp;
    int matchTime;
};

// Motor control structure
struct MotorControl {
    int front_left;
    int front_right;
    int back_left;
    int back_right;
};

// IMU data
struct IMUData {
    float gyro_x, gyro_y, gyro_z;
    float accel_x, accel_y, accel_z;
    float temp;
    bool initialized;
};

IMUData imuData = {0};

// Emergency fallback strategies
struct FallbackStrategy {
    String name;
    MotorControl motors;
    String condition;
};

FallbackStrategy fallbackStrategies[] = {
    {"emergency_retreat", {255, 255, 255, 255}, "edge_detected"},
    {"aggressive_attack", {255, 255, 255, 255}, "opponent_front"},
    {"turn_left", {150, -150, 150, -150}, "opponent_left"},
    {"turn_right", {-150, 150, -150, 150}, "opponent_right"},
    {"search_pattern", {100, -100, 100, -100}, "no_opponent"},
    {"stabilize", {0, 0, 0, 0}, "unstable"}
};

void setup() {
    Serial.begin(115200);
    
    // Initialize sensor pins
    for (int i = 0; i < IR_SENSOR_COUNT; i++) {
        pinMode(irSensorPins[i], INPUT);
    }
    for (int i = 0; i < EDGE_SENSOR_COUNT; i++) {
        pinMode(edgeSensorPins[i], INPUT_PULLUP);
    }
    
    // Initialize motor control pins
    pinMode(MOTOR_FRONT_LEFT_PIN, OUTPUT);
    pinMode(MOTOR_FRONT_RIGHT_PIN, OUTPUT);
    pinMode(MOTOR_BACK_LEFT_PIN, OUTPUT);
    pinMode(MOTOR_BACK_RIGHT_PIN, OUTPUT);
    
    // Initialize IMU
    initializeIMU();
    
    // Initialize XMotion communication
    xmotionSerial.begin(115200, SERIAL_8N1, 16, 17); // RX=16, TX=17
    
    // Connect to WiFi
    connectToWiFi();
    
    // Check cloud server health
    checkCloudHealth();
    
    Serial.println("Advanced Sumo Robot Client Initialized");
    Serial.println("Sensors: 8 IR + 4 Edge + IMU");
    Serial.println("Motors: 4 (front_left, front_right, back_left, back_right)");
}

void loop() {
    unsigned long currentTime = millis();
    
    // Health check
    if (currentTime - lastHealthCheck >= HEALTH_CHECK_INTERVAL) {
        checkCloudHealth();
        lastHealthCheck = currentTime;
    }
    
    // Decision cycle
    if (currentTime - lastDecisionTime >= DECISION_INTERVAL) {
        makeStrategicDecision();
        lastDecisionTime = currentTime;
    }
    
    delay(10);
}

void initializeIMU() {
    Wire.begin(IMU_SDA, IMU_SCL);
    Wire.beginTransmission(IMU_ADDRESS);
    Wire.write(0x6B); // PWR_MGMT_1 register
    Wire.write(0);    // Set to zero to wake up the MPU6050
    Wire.endTransmission(true);
    
    // Configure gyroscope range
    Wire.beginTransmission(IMU_ADDRESS);
    Wire.write(0x1B); // GYRO_CONFIG register
    Wire.write(0x00); // Set to ±250°/s
    Wire.endTransmission(true);
    
    // Configure accelerometer range
    Wire.beginTransmission(IMU_ADDRESS);
    Wire.write(0x1C); // ACCEL_CONFIG register
    Wire.write(0x00); // Set to ±2g
    Wire.endTransmission(true);
    
    imuData.initialized = true;
    Serial.println("IMU Initialized");
}

void readIMU() {
    if (!imuData.initialized) return;
    
    Wire.beginTransmission(IMU_ADDRESS);
    Wire.write(0x3B); // Start reading from ACCEL_XOUT_H register
    Wire.endTransmission(false);
    Wire.requestFrom(IMU_ADDRESS, 14, true); // Request 14 bytes
    
    if (Wire.available() == 14) {
        // Read accelerometer data
        imuData.accel_x = (Wire.read() << 8 | Wire.read()) / 16384.0;
        imuData.accel_y = (Wire.read() << 8 | Wire.read()) / 16384.0;
        imuData.accel_z = (Wire.read() << 8 | Wire.read()) / 16384.0;
        imuData.temp = (Wire.read() << 8 | Wire.read()) / 340.0 + 36.53;
        
        // Read gyroscope data
        imuData.gyro_x = (Wire.read() << 8 | Wire.read()) / 131.0;
        imuData.gyro_y = (Wire.read() << 8 | Wire.read()) / 131.0;
        imuData.gyro_z = (Wire.read() << 8 | Wire.read()) / 131.0;
    }
}

SensorData readAllSensors() {
    SensorData data;
    
    // Read IR sensors
    for (int i = 0; i < IR_SENSOR_COUNT; i++) {
        int rawValue = analogRead(irSensorPins[i]);
        data.irSensors[i] = rawValue / 4095.0; // Normalize to 0-1
    }
    
    // Read edge sensors
    for (int i = 0; i < EDGE_SENSOR_COUNT; i++) {
        data.edgeSensors[i] = digitalRead(edgeSensorPins[i]) == LOW ? 1 : 0; // Inverted logic
    }
    
    // Read IMU
    readIMU();
    data.imu.gyro_x = imuData.gyro_x;
    data.imu.gyro_y = imuData.gyro_y;
    data.imu.gyro_z = imuData.gyro_z;
    data.imu.accel_x = imuData.accel_x;
    data.imu.accel_y = imuData.accel_y;
    data.imu.accel_z = imuData.accel_z;
    data.imu.temp = imuData.temp;
    
    data.timestamp = millis();
    data.matchTime = (millis() / 1000) % 180; // 3 minute match
    
    return data;
}

void connectToWiFi() {
    WiFi.begin(ssid, password);
    Serial.print("Connecting to WiFi");
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println();
        Serial.print("WiFi connected! IP address: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println();
        Serial.println("WiFi connection failed!");
    }
}

void checkCloudHealth() {
    if (WiFi.status() != WL_CONNECTED) {
        cloudConnected = false;
        return;
    }
    
    HTTPClient http;
    http.begin(String(server_url) + health_endpoint);
    http.setTimeout(5000);
    
    int httpCode = http.GET();
    
    if (httpCode == 200) {
        cloudConnected = true;
        failedRequests = 0;
        Serial.println("Cloud AI server is healthy");
    } else {
        cloudConnected = false;
        Serial.print("Cloud server health check failed: ");
        Serial.println(httpCode);
    }
    
    http.end();
}

void makeStrategicDecision() {
    // Read all sensors
    SensorData sensorData = readAllSensors();
    
    if (cloudConnected) {
        // Try cloud AI decision first
        if (getCloudDecision(sensorData)) {
            return; // Success
        }
    }
    
    // Fallback to local decision
    Serial.println("Using fallback strategy");
    makeFallbackDecision(sensorData);
}

bool getCloudDecision(SensorData sensorData) {
    if (WiFi.status() != WL_CONNECTED) {
        return false;
    }
    
    HTTPClient http;
    http.begin(String(server_url) + decision_endpoint);
    http.addHeader("Content-Type", "application/json");
    http.setTimeout(2000); // 2 second timeout for decision
    
    // Create JSON payload
    DynamicJsonDocument doc(2048);
    
    // Add IR sensor data
    JsonArray irArray = doc.createNestedArray("ir_sensors");
    for (int i = 0; i < IR_SENSOR_COUNT; i++) {
        irArray.add(sensorData.irSensors[i]);
    }
    
    // Add edge sensor data
    JsonArray edgeArray = doc.createNestedArray("edge_sensors");
    for (int i = 0; i < EDGE_SENSOR_COUNT; i++) {
        edgeArray.add(sensorData.edgeSensors[i]);
    }
    
    // Add IMU data
    JsonObject imuObj = doc.createNestedObject("imu");
    imuObj["gyro_x"] = sensorData.imu.gyro_x;
    imuObj["gyro_y"] = sensorData.imu.gyro_y;
    imuObj["gyro_z"] = sensorData.imu.gyro_z;
    imuObj["accel_x"] = sensorData.imu.accel_x;
    imuObj["accel_y"] = sensorData.imu.accel_y;
    imuObj["accel_z"] = sensorData.imu.accel_z;
    imuObj["temp"] = sensorData.imu.temp;
    
    // Add metadata
    doc["timestamp"] = sensorData.timestamp;
    doc["match_time"] = sensorData.matchTime;
    
    String jsonString;
    serializeJson(doc, jsonString);
    
    int httpCode = http.POST(jsonString);
    
    if (httpCode == 200) {
        String response = http.getString();
        
        // Parse response
        DynamicJsonDocument responseDoc(2048);
        deserializeJson(responseDoc, response);
        
        // Extract decision
        String strategy = responseDoc["strategy"];
        JsonObject motors = responseDoc["motors"];
        float confidence = responseDoc["confidence"];
        String reasoning = responseDoc["reasoning"];
        String priority = responseDoc["priority"];
        float processingTime = responseDoc["processing_time_ms"];
        
        // Extract motor commands
        MotorControl motors_cmd;
        motors_cmd.front_left = motors["front_left"];
        motors_cmd.front_right = motors["front_right"];
        motors_cmd.back_left = motors["back_left"];
        motors_cmd.back_right = motors["back_right"];
        
        // Execute decision
        executeMotorCommand(motors_cmd);
        
        // Update state
        currentStrategy = strategy;
        
        // Log decision
        Serial.print("AI Strategy: ");
        Serial.print(strategy);
        Serial.print(" (");
        Serial.print(confidence);
        Serial.print(" confidence, ");
        Serial.print(processingTime);
        Serial.println("ms)");
        Serial.print("Motors: FL=");
        Serial.print(motors_cmd.front_left);
        Serial.print(" FR=");
        Serial.print(motors_cmd.front_right);
        Serial.print(" BL=");
        Serial.print(motors_cmd.back_left);
        Serial.print(" BR=");
        Serial.println(motors_cmd.back_right);
        
        failedRequests = 0;
        http.end();
        return true;
        
    } else {
        Serial.print("Cloud decision failed: ");
        Serial.println(httpCode);
        failedRequests++;
        
        if (failedRequests >= MAX_FAILED_REQUESTS) {
            cloudConnected = false;
            Serial.println("Too many failed requests, switching to fallback");
        }
        
        http.end();
        return false;
    }
}

void makeFallbackDecision(SensorData sensorData) {
    // Check for edge detection (highest priority)
    bool edgeDetected = false;
    for (int i = 0; i < EDGE_SENSOR_COUNT; i++) {
        if (sensorData.edgeSensors[i] == 1) {
            edgeDetected = true;
            break;
        }
    }
    
    if (edgeDetected) {
        executeFallbackStrategy("emergency_retreat");
        return;
    }
    
    // Check for opponent detection
    float maxIr = 0;
    int maxIrIndex = -1;
    for (int i = 0; i < IR_SENSOR_COUNT; i++) {
        if (sensorData.irSensors[i] > maxIr) {
            maxIr = sensorData.irSensors[i];
            maxIrIndex = i;
        }
    }
    
    if (maxIr > 0.3) { // Threshold for opponent detection
        if (maxIrIndex < 2) { // Front sensors
            executeFallbackStrategy("aggressive_attack");
        } else if (maxIrIndex < 4) { // Left sensors
            executeFallbackStrategy("turn_left");
        } else if (maxIrIndex < 6) { // Right sensors
            executeFallbackStrategy("turn_right");
        } else { // Back sensors
            executeFallbackStrategy("aggressive_attack");
        }
    } else {
        // Check robot stability
        if (abs(sensorData.imu.gyro_z) > 100) {
            executeFallbackStrategy("stabilize");
        } else {
            executeFallbackStrategy("search_pattern");
        }
    }
}

void executeFallbackStrategy(String strategyName) {
    for (int i = 0; i < 6; i++) {
        if (fallbackStrategies[i].name == strategyName) {
            executeMotorCommand(fallbackStrategies[i].motors);
            currentStrategy = strategyName;
            Serial.print("Fallback Strategy: ");
            Serial.println(strategyName);
            return;
        }
    }
    
    // Default strategy
    executeMotorCommand(fallbackStrategies[4].motors); // search_pattern
    currentStrategy = "search_pattern";
    Serial.println("Default fallback: search_pattern");
}

void executeMotorCommand(MotorControl motors) {
    // Clamp motor values
    motors.front_left = constrain(motors.front_left, -255, 255);
    motors.front_right = constrain(motors.front_right, -255, 255);
    motors.back_left = constrain(motors.back_left, -255, 255);
    motors.back_right = constrain(motors.back_right, -255, 255);
    
    // Control motors via PWM
    analogWrite(MOTOR_FRONT_LEFT_PIN, abs(motors.front_left));
    analogWrite(MOTOR_FRONT_RIGHT_PIN, abs(motors.front_right));
    analogWrite(MOTOR_BACK_LEFT_PIN, abs(motors.back_left));
    analogWrite(MOTOR_BACK_RIGHT_PIN, abs(motors.back_right));
    
    // Send to XMotion Mega V2 via UART
    String command = "MOTOR," + String(motors.front_left) + "," + String(motors.front_right) + 
                    "," + String(motors.back_left) + "," + String(motors.back_right) + ",1\n";
    xmotionSerial.print(command);
    xmotionSerial.flush();
}

void emergencyStop() {
    MotorControl stop = {0, 0, 0, 0};
    executeMotorCommand(stop);
    Serial.println("EMERGENCY STOP");
}

void printSensorData(SensorData data) {
    Serial.println("=== SENSOR DATA ===");
    Serial.print("IR Sensors: ");
    for (int i = 0; i < IR_SENSOR_COUNT; i++) {
        Serial.print(data.irSensors[i], 2);
        Serial.print(" ");
    }
    Serial.println();
    
    Serial.print("Edge Sensors: ");
    for (int i = 0; i < EDGE_SENSOR_COUNT; i++) {
        Serial.print(data.edgeSensors[i]);
        Serial.print(" ");
    }
    Serial.println();
    
    Serial.print("IMU - Gyro: ");
    Serial.print(data.imu.gyro_x, 2);
    Serial.print(" ");
    Serial.print(data.imu.gyro_y, 2);
    Serial.print(" ");
    Serial.print(data.imu.gyro_z, 2);
    Serial.println();
    
    Serial.print("IMU - Accel: ");
    Serial.print(data.imu.accel_x, 2);
    Serial.print(" ");
    Serial.print(data.imu.accel_y, 2);
    Serial.print(" ");
    Serial.print(data.imu.accel_z, 2);
    Serial.println();
    
    Serial.print("Match Time: ");
    Serial.print(data.matchTime);
    Serial.println("s");
    Serial.println("==================");
}
