# 🔌 XMotion Standalone Sumo Robot Wiring Guide

## 📋 **Complete Hardware Setup**

### **🎯 XMotion Mega V2 Pin Assignments**

#### **IR Sensors (5 total)**
```
Sensor Position          XMotion Pin    Purpose
-----------------        -----------    -------
Front Center Left   →    A0            Close opponent detection (3cm spacing)
Front Center Right  →    A1            Close opponent detection (3cm spacing)
Left Side          →    A2            Side opponent detection
Right Side         →    A3            Side opponent detection
Back Center        →    A4            Behind opponent detection
```

#### **Edge Sensors (4 total)**
```
Edge Position      XMotion Pin    Purpose
-------------      -----------    -------
Front Edge    →    D2            Front edge detection
Back Edge     →    D3            Back edge detection
Left Edge     →    D4            Left edge detection
Right Edge    →    D5            Right edge detection
```

#### **Motor Control (4 motors)**
```
Motor          PWM Pin    DIR Pin    Purpose
------         -------    -------    -------
Front Left  →    6         7         Front Left motor control
Front Right →    8         9         Front Right motor control
Back Left   →    10        11        Back Left motor control
Back Right  →    12        13        Back Right motor control
```

#### **IMU (MPU6050)**
```
IMU Pin        XMotion Pin    Purpose
-------        -----------    -------
VCC       →    3.3V          Power
GND       →    GND           Ground
SDA       →    SDA (A4)      I2C Data
SCL       →    SCL (A5)      I2C Clock
```

### **🔋 Power Distribution**
```
Battery (7.4V) → XMotion VIN
XMotion 5V     → Sensors VCC
XMotion 3.3V   → IMU VCC
```

## 🎯 **Sensor Layout Benefits**

### **Front Center Dual Sensors (3cm apart)**
- **Precise Centering**: Detect if opponent is slightly left/right of center
- **Distance Measurement**: Both sensors help determine exact distance
- **Tactical Advantage**: Make micro-adjustments for optimal positioning

### **Side Sensors**
- **Lateral Detection**: Detect opponents trying to go around
- **Counter-Attack**: Know when to turn and attack

### **Back Sensor**
- **Defensive Awareness**: Detect opponents behind
- **Counter-Attack**: Sharp forward attack when opponent is behind

## 🤖 **Robot Behavior Logic**

### **Priority-Based Decision Making**
1. **STABILIZE** (Highest Priority)
   - Robot spinning out of control
   - Stop all motors immediately

2. **EMERGENCY_RETREAT**
   - Any edge sensor triggered
   - Move away from edge immediately

3. **COUNTER_ATTACK**
   - Opponent detected behind
   - Sharp forward attack

4. **TACTICAL_POSITIONING**
   - Being pushed by stronger opponent
   - Turn away to get behind opponent

5. **AGGRESSIVE_ATTACK**
   - Close opponent detected
   - Smart directional attack

6. **SEARCH_PATTERN**
   - No opponent detected
   - Rotate to find opponent

### **Smart Directional Attacks**
- **Front Center Left**: Attack with slight right turn
- **Front Center Right**: Attack with slight left turn
- **Left Side**: Sharp right turn while attacking
- **Right Side**: Sharp left turn while attacking
- **Back Center**: Sharp forward counter attack

## ⚙️ **Configuration Parameters**

### **Sensor Thresholds**
```cpp
float irThreshold = 0.3;  // IR sensor threshold for opponent detection
float gyroThreshold = 100; // Gyro threshold for stability check
float accelThreshold = 0.5; // Acceleration threshold for push detection
```

### **Motor Speeds**
```cpp
// Search pattern
int searchSpeed = 150;

// Aggressive attack
int attackSpeed = 255;

// Tactical positioning
int positionSpeed = 200;

// Emergency retreat
int retreatSpeed = 255;
```

## 🚀 **Upload Instructions**

### **Step 1: Install Arduino IDE**
1. Download Arduino IDE from arduino.cc
2. Install XMotion board package
3. Install MPU6050 library: `Tools > Manage Libraries > Search "MPU6050"`

### **Step 2: Upload Code**
1. Connect XMotion to computer via USB
2. Select correct board and port
3. Upload `xmotion_standalone_sumo.ino`
4. Open Serial Monitor (115200 baud)

### **Step 3: Test System**
1. Press any key to start match
2. Monitor sensor readings in Serial Monitor
3. Test each sensor individually
4. Verify motor movements

## 🔧 **Troubleshooting**

### **Common Issues**
1. **Motors not moving**
   - Check motor wiring
   - Verify PWM and DIR pins
   - Check power supply

2. **Sensors not reading**
   - Check sensor wiring
   - Verify analog pins
   - Check sensor power

3. **IMU not working**
   - Check I2C wiring (SDA/SCL)
   - Verify 3.3V power
   - Check library installation

4. **Edge sensors not detecting**
   - Check digital pin wiring
   - Verify pull-up resistors
   - Test with multimeter

### **Debug Commands**
```cpp
// Add to setup() for debugging
Serial.println("🔍 Debug mode enabled");
Serial.println("IR readings: [FL, FR, LS, RS, BC]");
Serial.println("Edge readings: [F, B, L, R]");
Serial.println("IMU: GyroZ, AccelX, AccelY");
```

## 📊 **Performance Monitoring**

### **Serial Monitor Output**
```
🤖 State: ATTACK | IR: [0.45, 0.42, 0.01, 0.03, 0.02] | Edge: [0, 0, 0, 0] | Gyro: 5.2 | Accel: 0.02
```

### **State Transitions**
- **SEARCH** → **ATTACK** (opponent detected)
- **ATTACK** → **POSITION** (being pushed)
- **POSITION** → **COUNTER** (opponent behind)
- **Any** → **RETREAT** (edge detected)
- **Any** → **STABILIZE** (spinning)

## 🏆 **Competition Tips**

### **Pre-Match Setup**
1. Calibrate sensor thresholds
2. Test all edge sensors
3. Verify motor directions
4. Check IMU stability

### **During Match**
1. Monitor Serial output
2. Watch for edge detection
3. Verify opponent detection
4. Check motor responses

### **Post-Match Analysis**
1. Review Serial logs
2. Analyze sensor readings
3. Identify improvement areas
4. Adjust thresholds if needed

## 🔄 **Backup Options**

### **If ESP32 Fails**
1. Use XMotion standalone code
2. No WiFi required
3. Pure sensor-based logic
4. Immediate response

### **If AI Server Fails**
1. XMotion continues working
2. No cloud dependency
3. Local decision making
4. Reliable operation

## 💡 **Advanced Features**

### **Customizable Parameters**
- Adjust sensor thresholds
- Modify motor speeds
- Change decision logic
- Add new behaviors

### **Future Enhancements**
- Add buzzer for audio feedback
- Implement LED indicators
- Add match timer
- Create learning algorithms

---

**🎯 This standalone XMotion code provides a reliable backup system that works independently of ESP32 or AI server, ensuring your sumo robot can compete even if other systems fail!**
