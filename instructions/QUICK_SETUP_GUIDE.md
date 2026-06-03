# 🚀 Quick Setup Guide - Sumo Robot AI

## Your Server IP Address: `192.168.4.72:5000`

## Step 1: Start the Cloud Server

```bash
# In your terminal, run:
python advanced_sumo_ai_server.py
```

You should see:
```
Starting Advanced Sumo Robot AI Server...
Model: nickypro/tinyllama-15M
Parameters: 15,191,712
Sensors: 8 IR + 4 Edge + IMU
Motors: 4 (front_left, front_right, back_left, back_right)
* Running on all addresses (0.0.0.0)
* Running on http://127.0.0.1:5000
* Running on http://192.168.4.72:5000
```

## Step 2: Test the Server

```bash
# Test if server is working:
python test_connection.py
```

Expected output:
```
✅ Server Health Check PASSED
✅ AI Decision Test PASSED
🎉 All tests completed!
```

## Step 3: Upload ESP32 Code

1. **Open Arduino IDE**
2. **Load** `esp32_advanced_client.ino`
3. **Verify** the server URL is correct:
   ```cpp
   const char* server_url = "http://192.168.4.72:5000";
   ```
4. **Upload** to your ESP32

## Step 4: Hardware Connections

### IR Sensors (8x) - Analog Input
```
GPIO 34  → Front-Left IR
GPIO 35  → Front IR  
GPIO 32  → Front-Right IR
GPIO 33  → Right IR
GPIO 25  → Back-Right IR
GPIO 26  → Back IR
GPIO 27  → Back-Left IR
GPIO 14  → Left IR
```

### Edge Sensors (4x) - Digital Input
```
GPIO 18  → Front Edge
GPIO 19  → Back Edge
GPIO 21  → Left Edge
GPIO 22  → Right Edge
```

### Motors (4x) - PWM Output
```
GPIO 2   → Front Left Motor
GPIO 4   → Front Right Motor
GPIO 5   → Back Left Motor
GPIO 18  → Back Right Motor
```

### IMU (MPU6050) - I2C
```
GPIO 21  → SDA
GPIO 22  → SCL
3.3V     → VCC
GND      → GND
```

### XMotion Mega V2 - UART
```
GPIO 16  → RX (from XMotion)
GPIO 17  → TX (to XMotion)
```

## Step 5: Test the System

1. **Power on** your ESP32
2. **Open Serial Monitor** (115200 baud)
3. **Look for** these messages:
   ```
   WiFi connected! IP address: 192.168.x.x
   IMU Initialized
   Cloud AI server is healthy
   Advanced Sumo Robot Client Initialized
   ```

4. **Watch for** AI decisions:
   ```
   AI Strategy: search_pattern (0.85 confidence, 150.2ms)
   Motors: FL=100 FR=-100 BL=100 BR=-100
   ```

## Troubleshooting

### ❌ "WiFi connection failed!"
- Check WiFi credentials in the code
- Ensure you're on the same network as your computer

### ❌ "Cloud server health check failed"
- Make sure the server is running: `python advanced_sumo_ai_server.py`
- Check if Windows Firewall is blocking port 5000
- Verify the IP address is correct

### ❌ "Too many failed requests, switching to fallback"
- Check network connection
- Restart the cloud server
- Check server logs for errors

### ❌ Motors not responding
- Check motor connections
- Verify XMotion Mega V2 is powered
- Check UART communication

## 🎯 Expected Behavior

1. **No Opponent**: Robot searches in circular pattern
2. **Opponent Detected**: Robot attacks in that direction
3. **Edge Detected**: Robot immediately retreats
4. **Cloud Disconnected**: Robot uses fallback strategies

## 🔧 Advanced Configuration

### Adjust Decision Speed
```cpp
const unsigned long DECISION_INTERVAL = 150; // ms (faster = more responsive)
```

### Adjust Sensor Sensitivity
```cpp
if (maxIr > 0.3) { // Lower = more sensitive
```

### Enable Debug Output
```cpp
#define DEBUG_MODE 1
#define PRINT_SENSOR_DATA 1
```

## 🏆 Ready for Competition!

Your sumo robot now has:
- ✅ **Cloud-based AI** with TinyLama intelligence
- ✅ **8 IR sensors** for 360° opponent detection
- ✅ **4 edge sensors** for ring boundary awareness
- ✅ **4 motors** for omnidirectional movement
- ✅ **IMU** for stability and orientation
- ✅ **Fallback strategies** for reliability

**Good luck in your competition!** 🤖🏆
