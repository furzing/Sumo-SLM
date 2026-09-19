# XMotion Mega integration

XMotion Mega is an ATmega32U4/Arduino-Leonardo-class all-in-one controller with
its own motor drivers. Do not connect ESP32 motor PWM pins to it as though it
were an IFX007T. Keep the ESP32-S3 as the sensor and strategy processor; flash
the small `XMotionMotorBridge` sketch to XMotion and connect the two by UART.

## Required code

1. Flash `arduino/XMotionMotorBridge/XMotionMotorBridge.ino` to **XMotion
   Mega** using Arduino IDE with board **Arduino Leonardo**.
2. Build the ESP32 brain with PlatformIO target `xmotion`:

   ```powershell
   .\.venv\Scripts\platformio.exe run -e xmotion -t upload --upload-port COMx
   ```

The bridge drives the motor pins printed on your board: left `D9 PWM / D5 DIR`,
right `D10 PWM / D13 DIR`. It stops both motors within 80 ms if serial command
packets stop arriving.

## ESP32 <-> XMotion wiring

| From | To | Requirement |
|---|---|---|
| ESP32 GPIO43 TX | XMotion D0 / RX | Use a 3.3V-to-5V UART level shifter. |
| ESP32 GND | XMotion GND | Required common reference. |
| XMotion D1 / TX | Leave open | Do not connect its 5V signal to ESP32. |

The ESP UART is one-way; no return line is needed. The XMotion motor battery
input remains separate from ESP32 logic power. Never feed XMotion's 5V output
into an ESP32 GPIO.

## Sensor wiring stays on ESP32

The ICM-20948 stays on the ESP32: `SDI->GPIO8`, `SCLK->GPIO9`, `NCS->3.3V`,
`AD0->GND`, optional `INT->GPIO6`. The ML1, IR, and ToF pin assignments in
`docs/PINOUT.md` are unchanged.

## Bring-up order

1. Disconnect motors from the ground; leave ESP GPIO42 RUN open.
2. Flash the XMotion bridge. Its USB serial output should say `XMotion bridge
   ready`.
3. Wire the level-shifted ESP TX and common ground.
4. Flash the ESP32 `xmotion` target.
5. Verify IMU and all sensors, calibrate line sensors with `B` then `W`.
6. With wheels raised, temporarily ground GPIO42. After the configured five
   second delay, verify each motor direction. Adjust the bridge's two
   `*_INVERTED` constants if required and reflash **only XMotion**.
7. Test UART-failsafe: unplug the ESP TX link while wheels are raised; XMotion
   must stop within 80 ms.
