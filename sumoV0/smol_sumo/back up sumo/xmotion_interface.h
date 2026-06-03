/*
 * XMotion Mega V2 Interface for ESP32
 * Communication protocol for controlling motors and reading sensors
 */

#ifndef XMOTION_INTERFACE_H
#define XMOTION_INTERFACE_H

#include <Arduino.h>
#include <HardwareSerial.h>

class XMotionInterface {
private:
    HardwareSerial& serial;
    static const int BAUD_RATE = 115200;
    static const int COMMAND_TIMEOUT = 100; // ms
    
    // Motor control commands
    struct MotorCommand {
        int leftSpeed;    // -255 to 255
        int rightSpeed;   // -255 to 255
        bool enable;      // true to enable motors
    };
    
    // Sensor data structure
    struct SensorData {
        int leftSensor;
        int rightSensor;
        int frontSensor;
        int backSensor;
        int gyroX;
        int gyroY;
        int gyroZ;
        unsigned long timestamp;
    };
    
public:
    XMotionInterface(HardwareSerial& serialPort) : serial(serialPort) {}
    
    void begin() {
        serial.begin(BAUD_RATE);
        delay(1000); // Wait for XMotion to initialize
        Serial.println("XMotion Mega V2 Interface Initialized");
    }
    
    // Send motor control command to XMotion Mega V2
    bool sendMotorCommand(int leftSpeed, int rightSpeed, bool enable = true) {
        // Clamp speed values
        leftSpeed = constrain(leftSpeed, -255, 255);
        rightSpeed = constrain(rightSpeed, -255, 255);
        
        // Create command string: "MOTOR,leftSpeed,rightSpeed,enable\n"
        String command = "MOTOR," + String(leftSpeed) + "," + String(rightSpeed) + "," + (enable ? "1" : "0") + "\n";
        
        serial.print(command);
        serial.flush();
        
        // Wait for acknowledgment
        return waitForAck();
    }
    
    // Read sensor data from XMotion Mega V2
    bool readSensors(SensorData& data) {
        // Request sensor data
        serial.print("SENSORS\n");
        serial.flush();
        
        // Wait for response
        unsigned long startTime = millis();
        String response = "";
        
        while (millis() - startTime < COMMAND_TIMEOUT) {
            if (serial.available()) {
                char c = serial.read();
                if (c == '\n') {
                    break;
                }
                response += c;
            }
        }
        
        if (response.length() == 0) {
            return false;
        }
        
        // Parse response: "SENSORS,left,right,front,back,gyroX,gyroY,gyroZ"
        int values[7];
        int valueIndex = 0;
        String currentValue = "";
        
        for (int i = 0; i < response.length(); i++) {
            char c = response.charAt(i);
            if (c == ',') {
                if (valueIndex < 7) {
                    values[valueIndex] = currentValue.toInt();
                    valueIndex++;
                }
                currentValue = "";
            } else {
                currentValue += c;
            }
        }
        
        // Handle last value
        if (valueIndex < 7) {
            values[valueIndex] = currentValue.toInt();
        }
        
        // Populate sensor data structure
        data.leftSensor = values[0];
        data.rightSensor = values[1];
        data.frontSensor = values[2];
        data.backSensor = values[3];
        data.gyroX = values[4];
        data.gyroY = values[5];
        data.gyroZ = values[6];
        data.timestamp = millis();
        
        return true;
    }
    
    // Emergency stop
    void emergencyStop() {
        sendMotorCommand(0, 0, false);
        Serial.println("EMERGENCY STOP ACTIVATED");
    }
    
    // Set motor enable/disable
    bool setMotorEnable(bool enable) {
        return sendMotorCommand(0, 0, enable);
    }
    
private:
    bool waitForAck() {
        unsigned long startTime = millis();
        while (millis() - startTime < COMMAND_TIMEOUT) {
            if (serial.available()) {
                String response = serial.readStringUntil('\n');
                if (response.indexOf("OK") >= 0) {
                    return true;
                }
            }
        }
        return false;
    }
};

#endif // XMOTION_INTERFACE_H
