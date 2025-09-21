/*
 * ESP32 Cloud Client for Sumo Robot
 * Communicates with cloud-based TinyLama server
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <HardwareSerial.h>

// WiFi credentials
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Cloud server configuration
const char* server_url = "http://YOUR_SERVER_IP:5000";
const char* decision_endpoint = "/decision";
const char* health_endpoint = "/health";

// Sensor pins
#define LEFT_SENSOR_PIN 34
#define RIGHT_SENSOR_PIN 35
#define FRONT_SENSOR_PIN 32
#define BACK_SENSOR_PIN 33
#define GYRO_PIN 36

// Motor control pins (for XMotion Mega V2)
#define MOTOR_LEFT_PIN 25
#define MOTOR_RIGHT_PIN 26
#define MOTOR_ENABLE_PIN 27

// Communication with XMotion Mega V2
HardwareSerial xmotionSerial(2); // Use UART2

// Timing
unsigned long lastDecisionTime = 0;
const unsigned long DECISION_INTERVAL = 200; // 200ms decision cycle (5Hz)
unsigned long lastHealthCheck = 0;
const unsigned long HEALTH_CHECK_INTERVAL = 10000; // 10 seconds

// Robot state
String currentState = "search";
bool cloudConnected = false;
int failedRequests = 0;
const int MAX_FAILED_REQUESTS = 5;

// Emergency fallback decision matrix
struct FallbackDecision {
    int leftSensor;
    int rightSensor;
    int frontSensor;
    int backSensor;
    int leftMotor;
    int rightMotor;
    String action;
};

FallbackDecision fallbackRules[] = {
    {0, 0, 1, 0, 255, 255, "attack_forward"},
    {1, 0, 0, 0, 128, -128, "turn_left"},
    {0, 1, 0, 0, -128, 128, "turn_right"},
    {0, 0, 0, 1, -200, -200, "retreat"},
    {0, 0, 0, 0, 150, -150, "search"}
};

void setup() {
    Serial.begin(115200);
    
    // Initialize sensor pins
    pinMode(LEFT_SENSOR_PIN, INPUT);
    pinMode(RIGHT_SENSOR_PIN, INPUT);
    pinMode(FRONT_SENSOR_PIN, INPUT);
    pinMode(BACK_SENSOR_PIN, INPUT);
    pinMode(GYRO_PIN, INPUT);
    
    // Initialize motor control pins
    pinMode(MOTOR_LEFT_PIN, OUTPUT);
    pinMode(MOTOR_RIGHT_PIN, OUTPUT);
    pinMode(MOTOR_ENABLE_PIN, OUTPUT);
    digitalWrite(MOTOR_ENABLE_PIN, HIGH);
    
    // Initialize XMotion communication
    xmotionSerial.begin(115200, SERIAL_8N1, 16, 17); // RX=16, TX=17
    
    // Connect to WiFi
    connectToWiFi();
    
    // Check cloud server health
    checkCloudHealth();
    
    Serial.println("Sumo Robot Cloud Client Initialized");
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
        makeDecision();
        lastDecisionTime = currentTime;
    }
    
    delay(10);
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
    http.setTimeout(5000); // 5 second timeout
    
    int httpCode = http.GET();
    
    if (httpCode == 200) {
        cloudConnected = true;
        failedRequests = 0;
        Serial.println("Cloud server is healthy");
    } else {
        cloudConnected = false;
        Serial.print("Cloud server health check failed: ");
        Serial.println(httpCode);
    }
    
    http.end();
}

void makeDecision() {
    // Read sensor data
    SensorData sensorData = readSensors();
    
    if (cloudConnected) {
        // Try cloud decision first
        if (getCloudDecision(sensorData)) {
            return; // Success
        }
    }
    
    // Fallback to local decision
    Serial.println("Using fallback decision matrix");
    makeFallbackDecision(sensorData);
}

struct SensorData {
    int leftSensor;
    int rightSensor;
    int frontSensor;
    int backSensor;
    int gyro;
    String currentState;
    unsigned long timestamp;
};

SensorData readSensors() {
    SensorData data;
    data.leftSensor = digitalRead(LEFT_SENSOR_PIN);
    data.rightSensor = digitalRead(RIGHT_SENSOR_PIN);
    data.frontSensor = digitalRead(FRONT_SENSOR_PIN);
    data.backSensor = digitalRead(BACK_SENSOR_PIN);
    data.gyro = analogRead(GYRO_PIN);
    data.currentState = currentState;
    data.timestamp = millis();
    
    return data;
}

bool getCloudDecision(SensorData sensorData) {
    if (WiFi.status() != WL_CONNECTED) {
        return false;
    }
    
    HTTPClient http;
    http.begin(String(server_url) + decision_endpoint);
    http.addHeader("Content-Type", "application/json");
    http.setTimeout(3000); // 3 second timeout for decision
    
    // Create JSON payload
    DynamicJsonDocument doc(1024);
    doc["left_sensor"] = sensorData.leftSensor;
    doc["right_sensor"] = sensorData.rightSensor;
    doc["front_sensor"] = sensorData.frontSensor;
    doc["back_sensor"] = sensorData.backSensor;
    doc["gyro"] = sensorData.gyro;
    doc["current_state"] = sensorData.currentState;
    doc["timestamp"] = sensorData.timestamp;
    
    String jsonString;
    serializeJson(doc, jsonString);
    
    int httpCode = http.POST(jsonString);
    
    if (httpCode == 200) {
        String response = http.getString();
        
        // Parse response
        DynamicJsonDocument responseDoc(1024);
        deserializeJson(responseDoc, response);
        
        // Extract decision
        String action = responseDoc["action"];
        int leftMotor = responseDoc["left_motor"];
        int rightMotor = responseDoc["right_motor"];
        float confidence = responseDoc["confidence"];
        String reasoning = responseDoc["reasoning"];
        float processingTime = responseDoc["processing_time_ms"];
        
        // Execute decision
        executeDecision(action, leftMotor, rightMotor);
        
        // Update state
        currentState = action;
        
        // Log decision
        Serial.print("Cloud Decision: ");
        Serial.print(action);
        Serial.print(" (");
        Serial.print(confidence);
        Serial.print(" confidence, ");
        Serial.print(processingTime);
        Serial.println("ms)");
        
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
    // Find matching rule in fallback matrix
    for (int i = 0; i < 5; i++) {
        if (sensorData.leftSensor == fallbackRules[i].leftSensor &&
            sensorData.rightSensor == fallbackRules[i].rightSensor &&
            sensorData.frontSensor == fallbackRules[i].frontSensor &&
            sensorData.backSensor == fallbackRules[i].backSensor) {
            
            executeDecision(
                fallbackRules[i].action,
                fallbackRules[i].leftMotor,
                fallbackRules[i].rightMotor
            );
            
            currentState = fallbackRules[i].action;
            
            Serial.print("Fallback Decision: ");
            Serial.println(fallbackRules[i].action);
            return;
        }
    }
    
    // Default action if no rule matches
    executeDecision("search", 150, -150);
    currentState = "search";
    Serial.println("Default fallback: search");
}

void executeDecision(String action, int leftMotor, int rightMotor) {
    // Clamp motor values
    leftMotor = constrain(leftMotor, -255, 255);
    rightMotor = constrain(rightMotor, -255, 255);
    
    // Send to XMotion Mega V2
    sendToXMotion(leftMotor, rightMotor);
    
    // Also control directly via PWM (backup)
    if (leftMotor >= 0) {
        analogWrite(MOTOR_LEFT_PIN, leftMotor);
    } else {
        analogWrite(MOTOR_LEFT_PIN, 0); // Handle reverse differently
    }
    
    if (rightMotor >= 0) {
        analogWrite(MOTOR_RIGHT_PIN, rightMotor);
    } else {
        analogWrite(MOTOR_RIGHT_PIN, 0); // Handle reverse differently
    }
}

void sendToXMotion(int leftMotor, int rightMotor) {
    // Send command to XMotion Mega V2 via UART
    String command = "MOTOR," + String(leftMotor) + "," + String(rightMotor) + ",1\n";
    xmotionSerial.print(command);
    xmotionSerial.flush();
}

void emergencyStop() {
    sendToXMotion(0, 0);
    analogWrite(MOTOR_LEFT_PIN, 0);
    analogWrite(MOTOR_RIGHT_PIN, 0);
    Serial.println("EMERGENCY STOP");
}
