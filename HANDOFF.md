# Xumo robot firmware handoff

The current match controller is the **XMotion Mega V2 by itself**, using five
JS40F IR sensors, three line sensors, and optionally the DFRobot BNO055. The
current competition firmware is deterministic rules-only; there is no AI
model. Start with `docs/XMOTION_FIRMWARE_VERSIONS.md` to choose the full,
IR+line, or diagnostic IR-only sketch.

The ESP32-S3 N16R8 material below is retained as a separate later version. It
is not the firmware to flash for the current XMotion-only robot.

## Fastest path: Arduino IDE

This is the recommended path when somebody needs a single file to paste, build,
and flash.

1. Install Arduino IDE 2.x.
2. In **File > Preferences > Additional Boards Manager URLs**, add:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. In **Boards Manager**, install `esp32 by Espressif Systems`.
4. In **Library Manager**, install exactly these two libraries:
   - `SparkFun ICM-20948 Arduino Library`
   - `VL53L0X` by Pololu
5. Select **ESP32S3 Dev Module** and configure:
   - Flash size: **16 MB**
   - PSRAM: **OPI PSRAM**
   - CPU frequency: **240 MHz**
   - USB CDC on boot: **Enabled**
   - Upload mode: native USB / USB-CDC if the board exposes native USB;
     otherwise use the board's documented UART upload mode.
6. Make a new Arduino sketch named `XumoStandalone`.
7. Copy **every line** from
   [`arduino/XumoStandalone/XumoStandalone.ino`](arduino/XumoStandalone/XumoStandalone.ino)
   into that sketch, then click Upload.

That is the rules-only robot code to copy and paste. It was compiled against
the ESP32-S3 Arduino framework in this repository.

### Sensor logger instead of robot control

For fixed-length recordings, create a new sketch named `XumoSensorLogger` and
copy every line from
[`arduino/XumoSensorLogger/XumoSensorLogger.ino`](arduino/XumoSensorLogger/XumoSensorLogger.ino).

It never enables the motor H-bridge. At 115200 baud, send `R` in the serial
monitor to collect exactly 3,000 CSV rows: all sensors at 50 Hz for 60 seconds.
Send `S` to stop early. Change `LOG_SAMPLES` near the top to choose another
length.

## PlatformIO path

Use this if the whole repository is available and the team wants reproducible
builds. From the repository root:

```powershell
.\.venv\Scripts\platformio.exe run -e rules
.\.venv\Scripts\platformio.exe run -e rules -t upload
.\.venv\Scripts\platformio.exe device monitor -b 115200
```

On a different PC, the local `.venv` cannot be copied as a guarantee. Install
PlatformIO there, open the repository folder, and run the same commands. The
rules target is the code for a match; do not flash the `ai` target.

If the motor board is **XMotion Mega** and it is the only controller, use the
direct Arduino-Leonardo rules sketch documented in
[`docs/XMOTION_DIRECT.md`](docs/XMOTION_DIRECT.md). Do not use the ESP32
`rules` target in that architecture.

With the DFRobot BN0055/BNO055 module, use the more capable no-AI XMotion
sketch and wiring guide in [`docs/XMOTION_BNO055_GUIDE.md`](docs/XMOTION_BNO055_GUIDE.md).
The exact sensor-to-action and motor-command table is in
[`docs/XMOTION_LOGIC_CASES.md`](docs/XMOTION_LOGIC_CASES.md).
The three selectable XMotion builds, including the IR+line and IR-only
fallbacks, are listed in
[`docs/XMOTION_FIRMWARE_VERSIONS.md`](docs/XMOTION_FIRMWARE_VERSIONS.md).
The final physical sensor layout and complete pin table are in
[`docs/XMOTION_PIN_MAP.md`](docs/XMOTION_PIN_MAP.md).

## Wiring contract

All sensor logic must be 3.3 V and all logic grounds must share ESP32 GND. Do
not connect motor voltage to an ESP32 pin.

| Function | ESP32-S3 GPIO | Notes |
|---|---:|---|
| ML1 front-left / front-right / rear-left / rear-right | 1 / 2 / 4 / 5 | Analogue outputs, ADC1 |
| ICM-20948 `SDI` / `SCLK` / `INT` | 8 / 9 / 6 | `SDI` is SDA, `SCLK` is SCL; INT optional |
| GY-53 SDA / SCL / XSHUT | 21 / 18 / 7 | Tie GY-53 `PS` to GND for direct I2C |
| IR front-left / front-right / left / right | 10 / 11 / 12 / 13 | Digital, check output polarity |
| Left H-bridge INA / INB | 14 / 15 | PWM direction inputs |
| Right H-bridge INA / INB | 16 / 17 | PWM direction inputs |
| Left enable A / B | 38 / 39 | Assumed active-HIGH |
| Right enable A / B | 40 / 41 | Assumed active-HIGH |
| RUN switch | 42 | Open = motor STOP; GND = requested run |

Avoid GPIO 0, 3, 45, and 46 (strapping pins); GPIO 19/20 (native USB); GPIO
26–32 (flash); and GPIO 35–37 (OPI PSRAM on this N16R8 board).

For the pictured ICM-20948 header: wire `VCC` to 3.3 V, `GND` to GND, `NCS`
to 3.3 V, and `AD0` to GND. Leave `FSY`, `ACL`, and `ADA` unconnected. `NCS`
must not float: high selects I2C, which is the mode the firmware uses.

## First powered test: do this in order

1. Keep the wheels off the floor. Leave GPIO42 **open**.
2. Flash rules firmware and keep the robot still during IMU startup.
3. Send `B` while all four line sensors are over black.
4. Send `W` while all four line sensors are over the white border.
5. Send `P`. Each sensor needs a clearly separated black/white value. If the
   difference is under 200 ADC counts, do not run a match.
6. Enable serial output temporarily with `L`. Verify IR bits and ToF readings.
   Flip `IR_DETECTED_LEVEL` in the sketch if an IR sensor is inverted.
7. Temporarily connect GPIO42 to GND. The firmware waits five seconds, then
   arms the motors. Verify both positive motor commands drive the robot
   forward. If not, change `LEFT_MOTOR_INVERTED` or `RIGHT_MOTOR_INVERTED`.
8. Independently move each line sensor onto the white border at low motor
   power. Each must trigger an immediate retreat and recovery turn.
9. Disable serial logging with `L` before a match. It is already off by
   default in the current firmware.

The five-second delay is `MATCH_START_DELAY_MS`. Confirm the local contest
rulebook; change the constant only if its required starting delay differs.

## Field audit

### Fixed in the current code

- **Line polarity assumption removed.** Calibration now accepts either
  black-higher or white-higher analogue output, while retaining hysteresis.
- **Serial logging is off by default.** It cannot consume serial bandwidth in
  a competition match unless manually enabled.
- **Start delay added.** Closing the RUN switch requests a run; motors arm only
  after the five-second delay.
- **Edge safety has priority.** The 1 kHz controller overrides all attack and
  escape strategy whenever any white-border sensor triggers.
- **ToF is bounded.** Returns beyond 1.45 m are rejected for a 154 cm dohyo.
  Use 680 mm or less if the competition is the 77 cm mini class.

### Must be verified on the actual robot before any match

1. **Exact IFX007T board truth table.** The code assumes four active-HIGH
   enable/INH signals and two direction inputs per motor. Confirm the module's
   connector labels and logic table; a different board revision must be
   remapped before motor power is applied.
2. **H-bridge safe-off hardware.** GPIO42 is a software-controlled safety
   input, not a substitute for a physical motor power switch. Add a physical
   kill switch and ensure H-bridge enable inputs have defined pull-down states
   during ESP32 reset.
3. **IMU mounting axes.** The code assumes X forward, Y left, Z up. A rotated
   IMU makes push-side decisions wrong. Reorient the board or remap axes.
4. **Line-sensor height and calibration.** ML1 sensors need the intended small
   floor gap and must be recalibrated on the real black surface and real white
   border under competition lighting.
5. **ToF ring setting.** `1450 mm` is only appropriate for a 154 cm ring. The
   wrong setting can react to objects outside a smaller ring.
6. **No wheel encoders and no current sensors.** The code can infer an impact
   or a changing push from IMU and motor intent, but it cannot prove a steady,
   constant-velocity losing push. The break-contact behavior needs real ring
   testing and tuning.
7. **No automatic sensor fault lockout.** Missing IMU/ToF is reported at boot,
   but a line sensor unplugged in the field cannot be reliably distinguished
   from a valid analogue value by software alone. Treat a failed boot report or
   questionable line test as a no-run condition.
8. **No full hardware endurance test yet.** Validate power brownouts, I2C
   noise while motors run, connector strain, and thermal behavior before a
   tournament.

## Files to hand over

- Competition paste-and-flash sketch:
  `arduino/XumoStandalone/XumoStandalone.ino`
- Motor-safe recording sketch:
  `arduino/XumoSensorLogger/XumoSensorLogger.ino`
- Canonical modular firmware: `src/rules/` plus `src/common/`
- Pinout details: `docs/PINOUT.md`
- This handoff: `HANDOFF.md`
