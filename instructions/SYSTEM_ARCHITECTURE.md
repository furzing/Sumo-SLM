# 🏗️ Sumo Robot System Architecture

## Complete System Overview

```
┌─────────────────────────────────────────────────────────────────┐
│                        CLOUD SERVER                            │
│  ┌─────────────────────────────────────────────────────────┐   │
│  │              TinyLama AI Model                         │   │
│  │  ┌─────────────────────────────────────────────────┐   │   │
│  │  │  Sensor Data Analysis                          │   │   │
│  │  │  • 8 IR Sensors (360° coverage)               │   │   │
│  │  │  • 4 Edge Sensors (ring boundaries)           │   │   │
│  │  │  • IMU (orientation & stability)              │   │   │
│  │  └─────────────────────────────────────────────────┘   │   │
│  │                                                         │   │
│  │  ┌─────────────────────────────────────────────────┐   │   │
│  │  │  Strategic Decision Making                     │   │   │
│  │  │  • Aggressive Attack                          │   │   │
│  │  │  • Tactical Positioning                       │   │   │
│  │  │  • Edge Guard                                 │   │   │
│  │  │  • Emergency Retreat                          │   │   │
│  │  │  • Search Pattern                             │   │   │
│  │  └─────────────────────────────────────────────────┘   │   │
│  └─────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────┘
                                │
                                │ HTTP/JSON
                                │ (WiFi)
                                ▼
┌─────────────────────────────────────────────────────────────────┐
│                        ESP32 WROOM 32 UE                       │
│  ┌─────────────────────────────────────────────────────────┐   │
│  │              Sensor Processing                         │   │
│  │  ┌─────────────────────────────────────────────────┐   │   │
│  │  │  IR Sensors (8x) - GPIO 34,35,32,33,25,26,27,14│   │   │
│  │  │  Edge Sensors (4x) - GPIO 18,19,21,22          │   │   │
│  │  │  IMU (MPU6050) - GPIO 21,22 (I2C)              │   │   │
│  │  └─────────────────────────────────────────────────┘   │   │
│  └─────────────────────────────────────────────────────────┘   │
│                                │                               │
│  ┌─────────────────────────────────────────────────────────┐   │
│  │              Decision Processing                       │   │   │
│  │  • Cloud AI (primary)                                 │   │   │
│  │  • Fallback strategies (backup)                       │   │   │
│  │  • Emergency stop (safety)                            │   │   │
│  └─────────────────────────────────────────────────────────┘   │
│                                │                               │
│  ┌─────────────────────────────────────────────────────────┐   │
│  │              Motor Control                             │   │   │
│  │  • 4 PWM outputs (GPIO 2,4,5,18)                     │   │   │
│  │  • UART to XMotion Mega V2 (GPIO 16,17)              │   │   │
│  └─────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────┘
                                │
                                │ UART Commands
                                │ "MOTOR,FL,FR,BL,BR,EN"
                                ▼
┌─────────────────────────────────────────────────────────────────┐
│                    XMotion Mega V2 Controller                  │
│  ┌─────────────────────────────────────────────────────────┐   │
│  │              Motor Driver (30A x 2)                   │   │   │
│  │  • Motor 1 (M1) → Front Left Motor                    │   │   │
│  │  • Motor 2 (M2) → Front Right Motor                   │   │   │
│  │  • Motor 3 (M3) → Back Left Motor                     │   │   │
│  │  • Motor 4 (M4) → Back Right Motor                    │   │   │
│  └─────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────┘
                                │
                                │ High Current (30A)
                                ▼
┌─────────────────────────────────────────────────────────────────┐
│                        SUMO ROBOT                             │
│  ┌─────────────────────────────────────────────────────────┐   │
│  │              Physical Robot                            │   │   │
│  │  • 4 High-torque Motors (omnidirectional)             │   │   │
│  │  • 8 IR Sensors (opponent detection)                  │   │   │
│  │  • 4 Edge Sensors (ring boundary detection)           │   │   │
│  │  • IMU (stability & orientation)                      │   │   │
│  │  • Competition-ready chassis                          │   │   │
│  └─────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────┘
```

## Data Flow

### 1. Sensor Data Collection (ESP32)
```
IR Sensors → Analog Read → Normalize (0-1) → JSON Array
Edge Sensors → Digital Read → Binary (0/1) → JSON Array  
IMU → I2C Read → Gyro/Accel Data → JSON Object
```

### 2. Cloud AI Processing
```
Sensor Data → TinyLama Analysis → Strategic Decision → Motor Commands
```

### 3. Motor Control (XMotion Mega V2)
```
Motor Commands → UART → XMotion → PWM → Motors → Robot Movement
```

## Communication Protocols

### ESP32 ↔ Cloud Server
- **Protocol**: HTTP/JSON over WiFi
- **Endpoint**: `http://192.168.4.72:5000/decision`
- **Frequency**: 6.7Hz (150ms intervals)
- **Timeout**: 2 seconds
- **Fallback**: Local decision matrix

### ESP32 ↔ XMotion Mega V2
- **Protocol**: UART (115200 baud)
- **Format**: `"MOTOR,front_left,front_right,back_left,back_right,enable\n"`
- **Range**: -255 to 255 (motor speed)
- **Safety**: Emergency stop capability

## Power Distribution

### ESP32 Power
- **Voltage**: 3.3V - 5V
- **Current**: ~200mA (with WiFi)
- **Source**: Battery via voltage regulator

### XMotion Mega V2 Power
- **Voltage**: 7.4V - 12V (2S-3S LiPo)
- **Current**: Up to 30A per channel
- **Total Power**: Up to 360W

### Robot Power
- **Motors**: High-torque, high-speed
- **Sensors**: Low power consumption
- **Total System**: Optimized for 3-minute matches

## Safety Systems

### 1. Emergency Stop
- **Hardware**: Emergency stop button
- **Software**: Cloud timeout fallback
- **XMotion**: Built-in safety features

### 2. Edge Detection
- **Priority**: Highest (immediate retreat)
- **Sensors**: 4 edge sensors
- **Response**: <50ms

### 3. Fallback Strategies
- **Cloud Failure**: Local decision matrix
- **WiFi Failure**: Offline operation
- **Sensor Failure**: Safe mode

## Performance Specifications

### Decision Latency
- **Cloud AI**: <2 seconds
- **Local Fallback**: <50ms
- **Total System**: <150ms (6.7Hz)

### Sensor Update Rate
- **IR Sensors**: 100Hz
- **Edge Sensors**: 100Hz
- **IMU**: 100Hz
- **Decision Cycle**: 6.7Hz

### Motor Response
- **XMotion Processing**: <10ms
- **Motor Acceleration**: <100ms
- **Total Response**: <150ms

## Competition Readiness

### Hardware
- ✅ 8 IR sensors (360° coverage)
- ✅ 4 edge sensors (ring boundaries)
- ✅ 4 motors (omnidirectional)
- ✅ IMU (stability)
- ✅ XMotion Mega V2 (30A capacity)

### Software
- ✅ Cloud-based AI (TinyLama)
- ✅ Fallback strategies
- ✅ Emergency systems
- ✅ Real-time processing

### Strategy
- ✅ Aggressive attack
- ✅ Tactical positioning
- ✅ Edge guarding
- ✅ Emergency retreat
- ✅ Search patterns

**Ready for Competition!** 🏆🤖
