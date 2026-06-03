# Sumo Robot ESP32 Deployment

This project deploys an intelligent sumo robot using ESP32 WROOM 32 UE and XMotion Mega V2 controller, with optimized decision-making for real-time performance.

## Hardware Requirements

- **ESP32 WROOM 32 UE** (520KB RAM, 4MB Flash)
- **XMotion Mega V2** (30A x 2 All In One Controller)
- **Sensors:**
  - 4x Digital/Analog sensors (Left, Right, Front, Back)
  - 1x Gyroscope/IMU
- **Motors:** 2x High-torque motors (controlled by XMotion Mega V2)

## Architecture Overview

Instead of running the full TinyLama model (15M parameters) on the ESP32, this solution uses:

1. **Rule-based Decision Engine**: Pre-optimized decision matrix
2. **Real-time Sensor Processing**: <10ms sensor reading and filtering
3. **Low-latency Motor Control**: <100ms total decision-to-action time
4. **Hybrid Intelligence**: ESP32 handles real-time decisions, optional cloud processing for learning

## File Structure

```
├── sumo_robot_esp32.ino      # Main Arduino code for ESP32
├── xmotion_interface.h       # XMotion Mega V2 communication
├── sensor_processing.h       # Sensor data processing
├── decision_matrix.json      # Decision rules configuration
├── robot_config.json         # Hardware configuration
└── sumo_robot_esp32.py      # Deployment and optimization script
```

## Quick Start

### 1. Hardware Setup

**ESP32 Pin Connections:**
```
Sensor Pins:
- Left Sensor:   GPIO 34
- Right Sensor:  GPIO 35  
- Front Sensor:  GPIO 32
- Back Sensor:   GPIO 33
- Gyroscope:     GPIO 36

XMotion Communication:
- UART TX:       GPIO 17
- UART RX:       GPIO 16
- Motor Enable:  GPIO 27
```

**XMotion Mega V2 Setup:**
- Connect motors to Motor 1 and Motor 2 outputs
- Ensure 30A capacity for high-torque sumo motors
- Configure UART communication (115200 baud)

### 2. Software Installation

1. **Install Arduino IDE** with ESP32 support
2. **Upload the code:**
   ```bash
   # Upload sumo_robot_esp32.ino to your ESP32
   ```

3. **Configure sensors** in `robot_config.json`

### 3. Calibration

1. **Power on** the robot
2. **Calibrate sensors** - the robot will automatically calibrate on startup
3. **Test motor control** - verify XMotion communication
4. **Tune decision matrix** based on your robot's performance

## Decision Matrix

The robot uses a pre-optimized decision matrix instead of running the full LLM:

```json
{
  "scenarios": [
    {
      "name": "opponent_front",
      "sensors": {"left": 0, "right": 0, "front": 1, "back": 0},
      "action": "attack",
      "motors": {"left": 255, "right": 255}
    }
  ]
}
```

## Performance Specifications

- **Decision Latency**: <100ms
- **Sensor Update Rate**: 100Hz
- **Motor Response Time**: <50ms
- **Memory Usage**: ~200KB (well within ESP32 limits)
- **Power Consumption**: Optimized for battery operation

## Advanced Configuration

### Custom Decision Rules

Edit `decision_matrix.json` to add custom behaviors:

```json
{
  "name": "custom_behavior",
  "sensors": {"left": 1, "right": 1, "front": 0, "back": 0},
  "action": "aggressive_turn",
  "motors": {"left": 200, "right": -200}
}
```

### Sensor Calibration

The system automatically calibrates sensors on startup. For manual calibration:

```cpp
sensorProcessor.calibrateSensors();
sensorProcessor.calibrateGyro();
```

### Motor Control Tuning

Adjust motor speeds and behaviors in the decision matrix:

```cpp
// Example: More aggressive attack
{"left": 255, "right": 255}  // Full speed forward

// Example: Gentle turn
{"left": 128, "right": -128}  // Half speed turn
```

## Troubleshooting

### Common Issues

1. **Motors not responding:**
   - Check XMotion UART connection
   - Verify motor enable pin
   - Check power supply (30A capacity)

2. **Sensors not detecting:**
   - Run sensor calibration
   - Check pin connections
   - Adjust thresholds in code

3. **High latency:**
   - Reduce decision interval
   - Optimize sensor filtering
   - Check for memory leaks

### Debug Mode

Enable debug output by uncommenting debug lines in the main code:

```cpp
#define DEBUG_MODE 1
```

## Future Enhancements

1. **Machine Learning Integration:**
   - Collect sensor data during matches
   - Train improved decision rules
   - Deploy updated matrices wirelessly

2. **Advanced Sensors:**
   - Add camera for visual detection
   - Implement LIDAR for distance measurement
   - Add accelerometer for stability

3. **Cloud Connectivity:**
   - Upload match data for analysis
   - Download optimized decision matrices
   - Remote monitoring and control

## Contributing

1. Fork the repository
2. Create a feature branch
3. Test your changes thoroughly
4. Submit a pull request

## License

This project is open source. See LICENSE file for details.

## Support

For technical support:
- Check the troubleshooting section
- Review the Arduino serial monitor output
- Test individual components separately

---

**Note**: This solution prioritizes real-time performance over complex AI. The rule-based approach provides consistent, fast decision-making suitable for sumo robot competition.
