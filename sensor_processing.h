/*
 * Sensor Processing Library for Sumo Robot
 * Handles sensor data filtering, calibration, and preprocessing
 */

#ifndef SENSOR_PROCESSING_H
#define SENSOR_PROCESSING_H

#include <Arduino.h>

class SensorProcessor {
private:
    // Sensor calibration data
    struct SensorCalibration {
        int minValue;
        int maxValue;
        int threshold;
        bool inverted;
    };
    
    SensorCalibration sensors[4]; // left, right, front, back
    int sensorPins[4] = {34, 35, 32, 33};
    
    // Filtering parameters
    static const int FILTER_SIZE = 5;
    int sensorHistory[4][FILTER_SIZE];
    int historyIndex = 0;
    
    // Gyroscope data
    int gyroPin = 36;
    int gyroOffset = 0;
    int gyroCalibrationSamples = 100;
    
public:
    void begin() {
        // Initialize sensor pins
        for (int i = 0; i < 4; i++) {
            pinMode(sensorPins[i], INPUT);
        }
        pinMode(gyroPin, INPUT);
        
        // Initialize sensor history
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < FILTER_SIZE; j++) {
                sensorHistory[i][j] = 0;
            }
        }
        
        // Calibrate gyroscope
        calibrateGyro();
        
        Serial.println("Sensor Processor Initialized");
    }
    
    void calibrateSensors() {
        Serial.println("Calibrating sensors...");
        
        for (int sensor = 0; sensor < 4; sensor++) {
            int minVal = 1023;
            int maxVal = 0;
            
            // Take multiple readings for calibration
            for (int i = 0; i < 100; i++) {
                int reading = analogRead(sensorPins[sensor]);
                minVal = min(minVal, reading);
                maxVal = max(maxVal, reading);
                delay(10);
            }
            
            sensors[sensor].minValue = minVal;
            sensors[sensor].maxValue = maxVal;
            sensors[sensor].threshold = (minVal + maxVal) / 2;
            sensors[sensor].inverted = false;
            
            Serial.print("Sensor ");
            Serial.print(sensor);
            Serial.print(": min=");
            Serial.print(minVal);
            Serial.print(", max=");
            Serial.print(maxVal);
            Serial.print(", threshold=");
            Serial.println(sensors[sensor].threshold);
        }
    }
    
    void calibrateGyro() {
        Serial.println("Calibrating gyroscope...");
        
        long sum = 0;
        for (int i = 0; i < gyroCalibrationSamples; i++) {
            sum += analogRead(gyroPin);
            delay(10);
        }
        
        gyroOffset = sum / gyroCalibrationSamples;
        Serial.print("Gyro offset: ");
        Serial.println(gyroOffset);
    }
    
    // Read and process all sensors
    struct ProcessedSensorData {
        bool leftDetected;
        bool rightDetected;
        bool frontDetected;
        bool backDetected;
        int gyroValue;
        float confidence; // Overall confidence in sensor readings
    };
    
    ProcessedSensorData readSensors() {
        ProcessedSensorData data;
        
        // Read raw sensor values
        int rawValues[4];
        for (int i = 0; i < 4; i++) {
            rawValues[i] = analogRead(sensorPins[i]);
        }
        
        // Apply filtering
        for (int i = 0; i < 4; i++) {
            sensorHistory[i][historyIndex] = rawValues[i];
        }
        historyIndex = (historyIndex + 1) % FILTER_SIZE;
        
        // Calculate filtered values
        int filteredValues[4];
        for (int i = 0; i < 4; i++) {
            long sum = 0;
            for (int j = 0; j < FILTER_SIZE; j++) {
                sum += sensorHistory[i][j];
            }
            filteredValues[i] = sum / FILTER_SIZE;
        }
        
        // Determine detection status
        data.leftDetected = (filteredValues[0] > sensors[0].threshold) ^ sensors[0].inverted;
        data.rightDetected = (filteredValues[1] > sensors[1].threshold) ^ sensors[1].inverted;
        data.frontDetected = (filteredValues[2] > sensors[2].threshold) ^ sensors[2].inverted;
        data.backDetected = (filteredValues[3] > sensors[3].threshold) ^ sensors[3].inverted;
        
        // Read gyroscope
        data.gyroValue = analogRead(gyroPin) - gyroOffset;
        
        // Calculate confidence based on sensor consistency
        data.confidence = calculateConfidence(filteredValues);
        
        return data;
    }
    
    // Get sensor state as integer for decision matrix
    int getSensorState() {
        ProcessedSensorData data = readSensors();
        
        int state = 0;
        if (data.leftDetected) state |= 0x01;
        if (data.rightDetected) state |= 0x02;
        if (data.frontDetected) state |= 0x04;
        if (data.backDetected) state |= 0x08;
        
        return state;
    }
    
    // Check if robot is stable (not spinning too fast)
    bool isStable() {
        ProcessedSensorData data = readSensors();
        return abs(data.gyroValue) < 50; // Adjust threshold as needed
    }
    
    // Get distance estimate (if using analog sensors)
    float getDistanceEstimate(int sensorIndex) {
        if (sensorIndex < 0 || sensorIndex >= 4) return 0.0;
        
        int rawValue = analogRead(sensorPins[sensorIndex]);
        int filteredValue = 0;
        
        // Apply simple moving average
        for (int i = 0; i < FILTER_SIZE; i++) {
            filteredValue += sensorHistory[sensorIndex][i];
        }
        filteredValue /= FILTER_SIZE;
        
        // Convert to distance (calibrate based on your sensors)
        float normalizedValue = (float)(filteredValue - sensors[sensorIndex].minValue) / 
                               (sensors[sensorIndex].maxValue - sensors[sensorIndex].minValue);
        
        // Simple inverse relationship (closer = higher value)
        return 1.0 - normalizedValue;
    }
    
private:
    float calculateConfidence(int* values) {
        // Calculate confidence based on sensor reading stability
        float variance = 0.0;
        float mean = 0.0;
        
        // Calculate mean
        for (int i = 0; i < 4; i++) {
            mean += values[i];
        }
        mean /= 4.0;
        
        // Calculate variance
        for (int i = 0; i < 4; i++) {
            variance += (values[i] - mean) * (values[i] - mean);
        }
        variance /= 4.0;
        
        // Convert variance to confidence (lower variance = higher confidence)
        return max(0.0, 1.0 - (variance / 10000.0));
    }
};

#endif // SENSOR_PROCESSING_H
