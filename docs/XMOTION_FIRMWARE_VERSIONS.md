# XMotion competition firmware versions

All three sketches target **Arduino Leonardo** in Arduino IDE and use the same
five IR pins, motor pins, D11 start input, and five-second start delay. Copy one
complete `.ino` file into a same-named Arduino sketch; never combine them.

| Version | Sketch | Use |
|---|---|---|
| **XMotion Match Full** | `arduino/XMotionMatchFull/XMotionMatchFull.ino` | Preferred match build: IR + three line sensors + BNO055 push/impact logic |
| **XMotion Match No IMU** | `arduino/XMotionMatchNoIMU/XMotionMatchNoIMU.ino` | Match fallback: IR + line protection, without BNO055 decisions |
| **XMotion Bench IR Only RAW** | `arduino/XMotionBenchIROnly/XMotionBenchIROnly.ino` | Immediate unfiltered JS40F readings for contained bench diagnosis only; **no border protection** |
| **XMotion Bench IR Light Filter** | `arduino/XMotionBenchIRLightFilter/XMotionBenchIRLightFilter.ino` | Two consecutive 1 ms samples confirm each IR change; timeout fallback; **no border protection** |

The two match versions share calibration format version 6 in EEPROM.
After one has a valid `B`, `1`, `2`, `3` calibration, switching between those
two does not normally require recalibration. Send `P` after every upload and
continue only when it prints `calibration=VALID`.

The IR-only version has no calibration commands because it does not read line
sensors. Its `L` command toggles 50 Hz serial diagnostics. Never perform a
floor test with this version unless a physical barrier prevents the robot from
leaving the test area.

## Arduino IDE upload

1. Disconnect motor battery power and connect XMotion Micro-USB.
2. Select **Tools > Board > Arduino AVR Boards > Arduino Leonardo**.
3. Open or paste exactly one sketch from the table above.
4. Select the detected Leonardo port and click **Upload**.
5. Reconnect battery power only after the upload and a raised-wheel check.

For the full and IR+line builds, run the line calibration described in
`docs/XMOTION_BNO055_GUIDE.md`. For the full build, also verify the BNO055
mounting signs before a live test.
