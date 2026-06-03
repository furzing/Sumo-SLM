# 🚀 XMotion Robot Deployment Guide

## 🎯 **Quick Setup**

Deploy SmolLM-135M Sumo Robot AI on XMotion hardware with real-time sensor processing and strategy-based command generation.

## 🤖 **Hardware Requirements**

### **Minimum Specs**
- **CPU**: 4-core ARM or x86 processor
- **RAM**: 4GB (sufficient for 4-bit model)
- **Storage**: 2GB for model and code
- **Power**: 12V battery system
- **Sensors**: 4 IR sensors, 4 edge sensors, IMU

### **Recommended Specs**
- **CPU**: 8-core ARM or x86 processor
- **RAM**: 8GB (for optimal performance)
- **Storage**: 4GB SSD
- **Power**: 12V 5000mAh battery

## 📊 **Sensor Configuration**

### **IR Sensors (4) - Opponent Detection**
```python
IR_SENSORS = [front, left, right, back]  # 0-1 values
```

### **Edge Sensors (4) - Ring Boundary Detection**
```python
EDGE_SENSORS = [front, left, right, back]  # 0-1 values
```

### **IMU - Robot Orientation**
```python
IMU = {gyro_z, accel_x, accel_y}  # Float values
```

## 🔧 **Installation**

### **Step 1: Install Dependencies**
```bash
pip install torch transformers peft bitsandbytes accelerate flask numpy
```

### **Step 2: Create Model**
```bash
python fine_tune_smol_expert.py
```

### **Step 3: Test System**
```bash
python xmotion_sensor_simulator.py
python test_complete_system.py
```

## 🚀 **Deployment Options**

### **Option 1: Direct Control**
```python
from xmotion_robot_interface import XMotionAIController
controller = XMotionAIController()
controller.load_ai_model()
controller.run_ai_loop()
```

### **Option 2: Server Mode**
```bash
python xmotion_ai_server.py
# Server runs on http://localhost:5000
```

### **Option 3: Simulation Mode**
```bash
python xmotion_sensor_simulator.py
```

## 📡 **API Integration**

### **Update Sensor Data**
```python
import requests

sensor_data = {
    "ir_sensors": [1.0, 0.0, 0.0, 0.0],
    "edge_sensors": [0.1, 0.2, 0.1, 0.2],
    "imu": {"gyro_z": 5.0, "accel_x": 0.1, "accel_y": 0.1},
    "match_time": 45.2
}
requests.post('http://localhost:5000/sensors', json=sensor_data)
```

### **Get Motor Command**
```python
response = requests.get('http://localhost:5000/command')
command = response.json()
```

## 🎯 **Strategy Commands**

```python
AGGRESSIVE_ATTACK    -> motor_forward(100) + slight_turn()
TACTICAL_POSITIONING -> motor_forward(60) + strategic_turn()
EMERGENCY_RETREAT    -> motor_backward(80) + quick_turn()
COUNTER_ATTACK       -> motor_forward(70) + defensive_turn()
EDGE_AVOIDANCE       -> motor_backward(50) + away_from_edge()
SEARCH_PATTERN       -> motor_forward(40) + search_turn()
DEFENSIVE_STANCE     -> motor_forward(20) + hold_position()
```

## 🔋 **Power Management**

- **4-bit Quantization**: Reduces power consumption by 50%
- **CPU-only Operation**: No GPU power draw
- **Efficient Inference**: Sub-second decision making
- **Smart Sleep**: Reduced processing when idle

## 🏆 **Competition Setup**

### **Pre-Competition Checklist**
- [ ] Model loaded and tested
- [ ] Sensors calibrated
- [ ] Battery fully charged
- [ ] AI server running
- [ ] Strategy commands working
- [ ] Emergency stop functional

### **Competition Day**
```bash
# 1. Start AI server
python xmotion_ai_server.py

# 2. Verify status
curl http://localhost:5000/status

# 3. Run test
curl -X POST http://localhost:5000/test -H "Content-Type: application/json" -d '{"duration": 30}'

# 4. Start competition mode
curl -X POST http://localhost:5000/start
```

## 🐛 **Troubleshooting**

### **Common Issues**

#### **Model Loading Error**
```bash
ls -la smol_sumo_expert_lora/
python fine_tune_smol_expert.py
```

#### **Sensor Reading Issues**
```python
robot.test_ir_sensors()
robot.test_edge_sensors()
robot.test_imu()
```

#### **Performance Issues**
```bash
htop
free -h
export CUDA_VISIBLE_DEVICES=""
```

## 📊 **Performance Monitoring**

### **Key Metrics**
- **Response Time**: <500ms for AI decisions
- **Memory Usage**: <2GB RAM
- **CPU Usage**: 30-50% during operation
- **Battery Life**: 2-4 hours depending on usage

### **Monitoring Commands**
```bash
curl http://localhost:5000/status
htop
free -h
```

## 🎉 **Success Criteria**

### **Training Success**
- ✅ Model loads without errors
- ✅ 4-bit quantization working
- ✅ LoRA adapters loaded
- ✅ Inference speed <500ms

### **Deployment Success**
- ✅ Sensors reading correctly
- ✅ Motor commands executing
- ✅ AI decisions making sense
- ✅ Real-time performance maintained

### **Competition Readiness**
- ✅ All strategies working
- ✅ Emergency procedures tested
- ✅ Battery life sufficient
- ✅ Performance optimized

---

**Your XMotion robot is now ready for competition with expert-level AI!** 🚀🤖🏆
