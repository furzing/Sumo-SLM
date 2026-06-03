
// ESP32 Sumo Robot Decision Logic
// Optimized for real-time sensor processing

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// Sensor pins
#define LEFT_SENSOR_PIN 34
#define RIGHT_SENSOR_PIN 35
#define FRONT_SENSOR_PIN 32
#define BACK_SENSOR_PIN 33
#define GYRO_PIN 36

// Motor control pins (for XMotion Mega V2 communication)
#define MOTOR_LEFT_PIN 25
#define MOTOR_RIGHT_PIN 26
#define MOTOR_ENABLE_PIN 27

// Decision states
enum RobotState {
    SEARCH,     // Looking for opponent
    ATTACK,     // Moving toward opponent
    DEFEND,     // Defensive positioning
    RETREAT,    // Moving away from edge
    SPIN        // Spinning to find opponent
};

class SumoRobot {
private:
    RobotState currentState = SEARCH;
    int sensorReadings[5];
    unsigned long lastDecisionTime = 0;
    const unsigned long DECISION_INTERVAL = 100; // 100ms decision cycle
    
    // Simplified decision matrix (replaces complex LLM)
    struct DecisionRule {
        int leftSensor;
        int rightSensor;
        int frontSensor;
        int backSensor;
        RobotState action;
        int leftMotorSpeed;
        int rightMotorSpeed;
    };
    
    DecisionRule decisionMatrix[20] = {
        // Format: {left, right, front, back, action, leftSpeed, rightSpeed}
        {0, 0, 1, 0, ATTACK, 255, 255},      // Opponent in front
        {1, 0, 0, 0, SPIN, 128, -128},       // Opponent on left
        {0, 1, 0, 0, SPIN, -128, 128},       // Opponent on right
        {0, 0, 0, 1, RETREAT, -200, -200},   // Opponent behind
        {1, 1, 0, 0, ATTACK, 200, 200},      // Opponent on both sides
        {0, 0, 0, 0, SEARCH, 150, -150},     // No opponent detected
        // Add more rules as needed...
    };
    
public:
    void init() {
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
        
        Serial.begin(115200);
        Serial.println("Sumo Robot Initialized");
    }
    
    void readSensors() {
        sensorReadings[0] = digitalRead(LEFT_SENSOR_PIN);
        sensorReadings[1] = digitalRead(RIGHT_SENSOR_PIN);
        sensorReadings[2] = digitalRead(FRONT_SENSOR_PIN);
        sensorReadings[3] = digitalRead(BACK_SENSOR_PIN);
        sensorReadings[4] = analogRead(GYRO_PIN);
    }
    
    RobotState makeDecision() {
        // Find matching rule in decision matrix
        for (int i = 0; i < 20; i++) {
            if (sensorReadings[0] == decisionMatrix[i].leftSensor &&
                sensorReadings[1] == decisionMatrix[i].rightSensor &&
                sensorReadings[2] == decisionMatrix[i].frontSensor &&
                sensorReadings[3] == decisionMatrix[i].backSensor) {
                
                currentState = decisionMatrix[i].action;
                controlMotors(decisionMatrix[i].leftMotorSpeed, 
                            decisionMatrix[i].rightMotorSpeed);
                return currentState;
            }
        }
        
        // Default action if no rule matches
        currentState = SEARCH;
        controlMotors(150, -150);
        return currentState;
    }
    
    void controlMotors(int leftSpeed, int rightSpeed) {
        // Send commands to XMotion Mega V2
        // This would be customized based on your controller's protocol
        
        // Example: Send via UART to XMotion Mega V2
        String command = String(leftSpeed) + "," + String(rightSpeed) + "\n";
        Serial2.print(command);
        
        // Or control directly if using PWM
        analogWrite(MOTOR_LEFT_PIN, abs(leftSpeed));
        analogWrite(MOTOR_RIGHT_PIN, abs(rightSpeed));
    }
    
    void update() {
        if (millis() - lastDecisionTime >= DECISION_INTERVAL) {
            readSensors();
            makeDecision();
            lastDecisionTime = millis();
            
            // Debug output
            Serial.print("Sensors: ");
            for (int i = 0; i < 5; i++) {
                Serial.print(sensorReadings[i]);
                Serial.print(" ");
            }
            Serial.print("State: ");
            Serial.println(currentState);
        }
    }
};

SumoRobot robot;

void setup() {
    robot.init();
}

void loop() {
    robot.update();
    delay(10); // Small delay for stability
}
