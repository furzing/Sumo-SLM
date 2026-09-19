# Xumo ESP32-S3 controller

Competition firmware for an ESP32-S3-WROOM-1-N16R8 two-wheel sumo robot.

The project contains two separate firmware targets:

- `rules`: immediately usable deterministic controller. It never calls an AI model.
- `ai`: AI integration target. It currently identifies itself as `ai-fallback-rules` and safely uses the rules policy until a trained, quantized model is added and validated.

In both targets, the 1 kHz edge controller has final authority over the motors. A future model cannot suppress an edge escape.

## Build and flash

The primary reproducible flashing path is PlatformIO. An optional Arduino IDE
entry point for contributors is in [`arduino/README.md`](arduino/README.md);
both paths use the same real-time C++ controller.

Install PlatformIO, connect the board through its native USB connector, and run:

```powershell
.\.venv\Scripts\platformio.exe run -e rules
.\.venv\Scripts\platformio.exe run -e rules -t upload
.\.venv\Scripts\platformio.exe device monitor -b 115200
```

The AI-ready target builds with:

```powershell
.\.venv\Scripts\platformio.exe run -e ai
```

Do not perform the first powered test with the wheels touching the floor.

## Required first setup

1. Wire the board according to [`docs/PINOUT.md`](docs/PINOUT.md).
2. Leave GPIO42 disconnected/open so the motors remain disabled.
3. Flash the `rules` target.
4. Keep the robot motionless during boot while IMU bias is measured.
5. In the serial monitor, place all four line sensors over black and send `B`.
6. Place all four line sensors over the white border and send `W`.
7. Send `P` to verify that every black value is clearly higher than its white value.
8. Verify the four IR bits and ToF distance in the CSV stream.
9. Lift the robot and temporarily connect GPIO42 to GND. Verify that positive commands drive both wheels forward. If not, change `LEFT_MOTOR_INVERTED` or `RIGHT_MOTOR_INVERTED` in `include/xumo_config.hpp`.
10. Test every line sensor independently at low motor power before full-speed operation.

Serial commands:

- `B`: capture black line-sensor calibration
- `W`: capture white line-sensor calibration
- `P`: print saved calibration
- `L`: enable/disable the 50 Hz CSV stream
- `H`: help

Calibration is stored in ESP32 nonvolatile preferences and is refused while RUN is active.

## Runtime behavior

- Edge and motor loop: 1 kHz on core 1
- IMU loop: 250 Hz on core 0
- ToF loop: approximately 40 Hz on a separate I2C controller
- CSV logging: 50 Hz, low priority
- H-bridge PWM: 20 kHz

The AI plan and its safety gate are documented in
[`docs/AI_DEPLOYMENT_PLAN.md`](docs/AI_DEPLOYMENT_PLAN.md). The current `ai`
target is deliberately a rules fallback until real, labeled hardware data has
been collected and a model has passed those gates.

For fixed-length raw sensor captures, flash the motor-safe single-file logger:
[`arduino/XumoSensorLogger/XumoSensorLogger.ino`](arduino/XumoSensorLogger/XumoSensorLogger.ino).
It outputs exactly 3,000 samples (60 seconds) after `R` is sent over serial.

The GY-53 must be placed in direct I2C mode by connecting `PS` to GND. The firmware talks directly to its VL53L0X and configures a 20 ms measurement budget.

## Safety notes

- GPIO42 is fail-safe: open means STOP, connected to GND means RUN.
- The H-bridge motor supply does not connect to any ESP32 power pin.
- All logic grounds must be common unless the exact motor-driver module explicitly provides and documents galvanic isolation.
- Power the ML1, JS40F, ICM-20948 and GY-53 logic from 3.3 V for safe ESP32 inputs.
- Confirm the exact IFX007T module's `IN`, `INH`, and truth table before applying motor power. The firmware assumes two half-bridge inputs per motor and active-high enables.

## Code map

- `src/rules/main.cpp`: rules-only entry point
- `src/ai/main.cpp`: separate AI-ready entry point
- `src/common/edge_escape.*`: non-negotiable edge reflexes
- `src/common/policy.*`: attack/search/break-contact rules and AI integration point
- `src/common/situation_estimator.*`: sensor-to-label logic
- `src/common/runtime.*`: tasks, logging and arbitration
- `include/xumo_config.hpp`: pins and tuning constants
