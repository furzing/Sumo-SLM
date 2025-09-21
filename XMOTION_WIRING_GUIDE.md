# XMotion Mega V2 Wiring Guide

## 🔌 ESP32 ↔ XMotion Mega V2 Connection

### UART Communication
```
ESP32 WROOM 32 UE    →    XMotion Mega V2
GPIO 16 (RX)        →    TX (Motor Controller)
GPIO 17 (TX)        →    RX (Motor Controller)
GND                 →    GND
3.3V                →    3.3V (if needed for level shifting)
```

### Motor Connections to XMotion Mega V2
```
XMotion Mega V2 Motor Outputs:
├── Motor 1 (M1)    → Front Left Motor
├── Motor 2 (M2)    → Front Right Motor  
├── Motor 3 (M3)    → Back Left Motor
└── Motor 4 (M4)    → Back Right Motor
```

## 📡 Communication Protocol

The ESP32 sends commands to XMotion Mega V2 via UART:

```cpp
// Command format: "MOTOR,front_left,front_right,back_left,back_right,enable\n"
String command = "MOTOR,255,255,255,255,1\n";
xmotionSerial.print(command);
```

### XMotion Mega V2 Expected Commands:
- **MOTOR,FL,FR,BL,BR,EN** - Set motor speeds (-255 to 255)
- **STOP** - Emergency stop all motors
- **STATUS** - Get motor status

## ⚡ Power Requirements

### XMotion Mega V2 Power:
- **Input Voltage**: 7.4V - 12V (2S-3S LiPo)
- **Current Capacity**: 30A per channel (2 channels)
- **Total Power**: Up to 360W

### ESP32 Power:
- **Input Voltage**: 3.3V - 5V
- **Current**: ~200mA (with WiFi)

## 🔧 XMotion Mega V2 Configuration

### DIP Switch Settings:
- **SW1**: Motor 1 direction (ON = reverse)
- **SW2**: Motor 2 direction (ON = reverse)
- **SW3**: Communication protocol (UART)
- **SW4**: Enable/disable

### Jumper Settings:
- **JP1**: Motor enable (closed = enabled)
- **JP2**: Communication mode (UART)

## 🚨 Safety Features

1. **Emergency Stop**: XMotion has built-in emergency stop
2. **Overcurrent Protection**: 30A limit per channel
3. **Thermal Protection**: Auto-shutdown if overheating
4. **Low Voltage Protection**: Prevents battery damage

## 📋 Wiring Checklist

- [ ] ESP32 TX (GPIO 17) → XMotion RX
- [ ] ESP32 RX (GPIO 16) → XMotion TX  
- [ ] Common GND connection
- [ ] Motor 1 → Front Left Motor
- [ ] Motor 2 → Front Right Motor
- [ ] Motor 3 → Back Left Motor
- [ ] Motor 4 → Back Right Motor
- [ ] Power supply 7.4V-12V to XMotion
- [ ] 3.3V-5V to ESP32
- [ ] All connections secure and insulated
