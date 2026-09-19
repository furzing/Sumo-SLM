# Arduino IDE firmware choices

For the current XMotion-only robot, use exactly one of these Arduino Leonardo
sketches:

- `XMotionMatchFull/XMotionMatchFull.ino` — primary competition build.
- `XMotionMatchNoIMU/XMotionMatchNoIMU.ino` — competition fallback.
- `XMotionBenchIROnly/XMotionBenchIROnly.ino` — raw, unfiltered IR response for contained bench tests only;
- `XMotionBenchIRLightFilter/XMotionBenchIRLightFilter.ino` — light two-sample IR confirmation for contained bench tests only;
  it has no border protection.

Their authoritative wiring diagram is `../docs/XMOTION_PIN_MAP.md`. Do not use
anything under `legacy/` for the current robot.

## Retained ESP32 workflow

Arduino IDE can build the same FreeRTOS-based C++ controller; it does not make
the motor loop less real-time. It is optional: the repository's reproducible
PlatformIO build remains the primary flashing path.

To use Arduino IDE, set its Sketchbook location to `E:\xumo\arduino`, install
the `esp32` board package from Espressif, SparkFun's ICM-20948 library, and
Pololu's VL53L0X library. Open `XumoRules/XumoRules.ino`.

Choose `ESP32S3 Dev Module`, 16 MB flash, OPI PSRAM, 240 MHz CPU, and enable
USB CDC on boot. Keep the complete repository layout intact: `XumoCore`
references the shared controller under `src` and configuration under `include`.

For a genuinely single paste-and-flash file, use
[`XumoStandalone/XumoStandalone.ino`](XumoStandalone/XumoStandalone.ino). It
has the rules-only controller, calibration commands, and all project logic in
one sketch. It still needs the two listed Arduino libraries because they supply
the ICM-20948 and VL53L0X hardware drivers.
# XMotion AI version

`XMotionMatchAI/XMotionMatchAI.ino` is the separately uploadable hybrid neural
controller. Keep its generated `xmotion_nn_model.h` beside the sketch. See
`../docs/XMOTION_AI.md` for upload, calibration, architecture, and validation.
