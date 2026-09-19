# XMotion Mega + BNO055 no-AI run guide

## Upload

1. Install Arduino IDE 2.x and connect XMotion by its Micro-USB port.
2. Select **Tools > Board > Arduino AVR Boards > Arduino Leonardo**.
3. Create a sketch called `XMotionMatchFull`.
4. Copy every line from `arduino/XMotionMatchFull/XMotionMatchFull.ino`.
5. Upload. No external Arduino library is required.

## Wiring (battery disconnected)

See `docs/XMOTION_PIN_MAP.md` for the top-view placement diagram.

| Item | XMotion Mega connection |
|---|---|
| Left motor | `Left Motor` output pads |
| Right motor | `Right Motor` output pads |
| Battery | `8V–24V + / -` input only |
| ML1 front-middle signal / V+ / G | `A4` / `5V` / `GND` |
| QTR1A rear-left OUT / +5V / GND | `A2` / `5V` / `GND` |
| QTR1A rear-right OUT / +5V / GND | `A1` / `5V` / `GND` |
| JS40F hard-left / hard-right | `D0` / `D4` |
| JS40F front-left / front-middle / front-right | `D1` / `D14` / `D12` |
| BNO055 VCC / GND | XMotion I2C-header `5V` / `GND` |
| BNO055 SCL / SDA | XMotion OLED/I2C header `D3/SCL` / `D2/SDA` |
| BNO055 INT, BOOT, PS1, PS2, BL-IND, RST | Leave open |

Use the small vertical header immediately beside the ATmega32U4, between the
RESET and START areas, marked `OLED`. Follow its silkscreen labels rather than
counting pin positions: BNO `SDA` goes to `D2/SDA`, BNO `SCL` goes to
`D3/SCL`, BNO `VCC` goes to the adjacent `VCC/5V`, and BNO `GND` goes to the
adjacent `GND`. The pictured DFRobot BN0055 module accepts 5 V at VCC and has
I2C level shifting. Its address is automatically probed at `0x28` and `0x29`.

## BNO055 mounting orientation

Mount the BNO055 rigidly and flat, close to the robot's center and preferably
near the midpoint between the wheels. Its axes must be:

- `+X` toward the front blade of the robot.
- `+Y` toward the robot's left side.
- `+Z` upward, out of the top of the robot.

Use the module's actual axis marks if present; do not infer the axes from the
connector location. The current firmware does not remap a rotated sensor. If
the module has no readable axis marks, hold it temporarily before gluing and
use `L` logging to verify: a short forward shove must initially make `AX`
positive, a short left shove must initially make `AY` positive, and a
counter-clockwise/left turn must make `GZ` positive. Rotate the board until all
three tests agree. A 180-degree flat rotation reverses X and Y; a 90-degree
flat rotation swaps them. Do not mount the board vertically with this firmware.

Use rigid standoffs or thin firm mounting tape. Keep it away from motor cans,
loose vibrating panels, and high-current motor/battery wires. Do the sign test
again after final mounting and before enabling the motors.

## Calibration and field test

1. Keep wheels raised and leave the start/MicroStart signal inactive.
2. Open Serial Monitor at **115200**. Startup should report
   `BNO055=configured 0x28` (or `0x29`). The controller can still run its edge
   and IR rules without the BNO055, but IMU push detection will be degraded.
3. Put the robot normally on the black ring so all three line sensors see
   black; send `B`. This intentionally clears previous white captures.
4. Put only the front-middle ML1 over the real white border; send `1`.
5. Put only the rear-left QTR1A over white; send `2`.
6. Put only the rear-right QTR1A over white; send `3`. Alternatively, if all
   three can see a matching white calibration surface simultaneously, send
   `W` once instead of `1`, `2`, and `3`.
7. Send `P`. Each black/white pair must differ by at least 40 ADC counts and
   the final line must say `calibration=VALID`. Otherwise change
   height/light/aim and redo both captures. The robot refuses to arm while the
   calibration is invalid.
8. Send `L`, place an object in front of each JS40F, and confirm its bit
   changes. The default is detection `HIGH`; change `IR_DETECTED_LEVEL` only
   if the test proves it is inverted.
9. Use `I` to print BNO055 status. Verify the mounting-axis sign test above.
   It runs in IMU-plus mode, which avoids using a magnetometer near high motor
   current.
10. Trigger D11/MicroStart with wheels raised. It waits five seconds, then
   drives. Correct `LEFT_INVERTED` or `RIGHT_INVERTED` only after this test.
11. Test all three line sensors independently on the white border at low
   power. Edge escape must override opponent and push behavior every time.

The front-middle sensor detects a straight forward crossing. The two front
corners still have no line coverage, so test diagonal approaches carefully.
Adding front-left and front-right sensors would be required for complete
front-edge coverage.

This firmware uses calibration format version 6 because the current wiring is
rear-left `A2` and rear-right `A1`. Run `B` followed by `1`, `2`, and `3`
after uploading it; older stored calibration is intentionally rejected.

The complete decision table, sensor thresholds, and exact left/right motor
commands are in `docs/XMOTION_LOGIC_CASES.md`.

## Five-IR arrangement replaces the laser

The GY-53/VL53L0X is intentionally not used. The five JS40F sensors are three
across the front (left, center, right) plus one on each side. There is no rear
opponent sensor. The center sensor produces a straight attack, center plus a
front corner produces a gentler correction, and a corner alone produces a
harder tracking curve.

## Fallback firmware

- `arduino/XMotionMatchNoIMU/XMotionMatchNoIMU.ino` keeps all IR and border
  behavior but removes the IMU. This is the recommended fallback if BNO055
  behavior is poor. It uses the same line calibration stored in EEPROM.
- `arduino/XMotionBenchIROnly/XMotionBenchIROnly.ino` removes the IMU and all border
  sensing. It is for raised-wheel or contained diagnosis only; it can drive
  straight off the ring.
