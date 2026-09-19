# Wiring pinout — ESP32-S3 N16R8

This mapping targets an ESP32-S3-DevKitC-1-style board carrying an ESP32-S3-WROOM-1-N16R8 module.

## Sensors

| Device | Device signal | ESP32-S3 GPIO | Notes |
|---|---|---:|---|
| ML1 front-left | Analog OUT | GPIO1 | ADC1; power from 3.3 V |
| ML1 front-right | Analog OUT | GPIO2 | ADC1; power from 3.3 V |
| ML1 rear-left | Analog OUT | GPIO4 | ADC1; power from 3.3 V |
| ML1 rear-right | Analog OUT | GPIO5 | ADC1; power from 3.3 V |
| ICM-20948 | SDI | GPIO8 | I2C SDA; use the `SDI` header label in the photo |
| ICM-20948 | SCLK | GPIO9 | I2C SCL; use the `SCLK` header label in the photo |
| ICM-20948 | INT | GPIO6 | Reserved; optional in current firmware |
| ICM-20948 | NCS | 3.3 V | **Required:** high selects I2C; do not leave it floating |
| ICM-20948 | AD0 | GND | Preferred address 0x68; firmware also tries 0x69 |
| ICM-20948 | FSY, ACL, ADA | Leave open | Unused frame-sync and auxiliary-I2C pins |
| GY-53/VL53L0X | SDA | GPIO21 | Dedicated ToF I2C bus |
| GY-53/VL53L0X | SCL | GPIO18 | Dedicated ToF I2C bus |
| GY-53/VL53L0X | XSHUT | GPIO7 | Active-low reset |
| GY-53/VL53L0X | PS | GND | Selects direct VL53L0X I2C mode |
| JS40F front-left | OUT | GPIO10 | 3.3 V logic; default detection level is LOW |
| JS40F front-right | OUT | GPIO11 | 3.3 V logic; default detection level is LOW |
| JS40F left | OUT | GPIO12 | 3.3 V logic; default detection level is LOW |
| JS40F right | OUT | GPIO13 | 3.3 V logic; default detection level is LOW |

All sensor grounds connect to ESP32 logic ground.

## Motor driver

| Function | ESP32-S3 GPIO | Typical module label |
|---|---:|---|
| Left half-bridge A command | GPIO14 | L_IN1 / LA_IN / LPWM |
| Left half-bridge B command | GPIO15 | L_IN2 / LB_IN / RPWM |
| Right half-bridge A command | GPIO16 | R_IN1 / RA_IN / LPWM |
| Right half-bridge B command | GPIO17 | R_IN2 / RB_IN / RPWM |
| Left A enable | GPIO38 | LA_INH / LA_EN |
| Left B enable | GPIO39 | LB_INH / LB_EN |
| Right A enable | GPIO40 | RA_INH / RA_EN |
| Right B enable | GPIO41 | RB_INH / RB_EN |
| Run/start input | GPIO42 | Active LOW; open=STOP, GND=RUN |

IFX007T boards are not standardized. Use the following adaptation rules:

- Four separate `INH/EN` pins: connect all four as listed.
- One enable per motor channel: use GPIO38 for left enable and GPIO40 for right enable; leave GPIO39 and GPIO41 unconnected.
- No exposed enable pins: leave GPIO38–41 unconnected. Confirm the board handles disable safely before powering motors.
- Never join two ESP32 output pins together.

The control assumption is:

```text
INA PWM, INB LOW  -> one direction
INA LOW, INB PWM  -> opposite direction
INA LOW, INB LOW  -> coast
```

Confirm this against the exact module markings/datasheet. First direction test must be performed with wheels lifted.

## Pins intentionally unavailable/reserved

| GPIO | Reason |
|---|---|
| GPIO0, 3, 45, 46 | Boot-strapping pins |
| GPIO19, 20 | Native USB D-/D+ used for flashing and logging |
| GPIO26–32 | Flash interface; do not use |
| GPIO35–37 | Connected internally to octal PSRAM on N16R8 |
| GPIO43, 44 | Kept free for UART0 recovery/debugging |

## Power domains

```text
Battery -> fuse/switch -> IFX007T motor supply
Battery -> regulated logic supply -> ESP32 board
ESP32 3.3 V -> ML1, JS40F, ICM-20948, GY-53 logic
Logic GND <-> sensor GND <-> driver logic GND
```

Do not power the motors through the ESP32 board and do not connect battery voltage to an ESP32 GPIO.
