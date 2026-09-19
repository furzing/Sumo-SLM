# XMotion robot pin and placement map

All directions are from the robot's point of view when viewed from above. The
front is the blade; left and right are the robot's own left and right.

```text
                         FRONT / BLADE
        +------------------------------------------------+
        |  Front-left IR   Front-middle IR  Front-right IR|
        |       D1               D14              D12      |
        |                         A4                         |
        |                 Front line sensor                 |
        |                                                    |
        | D0                                             D4 |
        | Hard-left IR                         Hard-right IR |
        |                                                    |
        |       BNO055 near the center: +X forward           |
        |                    +Y left                          |
        |                                                    |
        | LEFT MOTOR                              RIGHT MOTOR|
        | XMotion Left output                  XMotion Right |
        | D9 PWM / D5 DIR                   D10 PWM / D13 DIR|
        |                                                    |
        | A2                                             A1 |
        | Rear-left line sensor       Rear-right line sensor|
        +----------------------------------------------------+
                              REAR
```

## Complete XMotion wiring table

| Robot device | Signal wire goes to | Power |
|---|---|---|
| Hard-left JS40F | `D0` | `5V`, common `GND` |
| Front-left JS40F | `D1` | `5V`, common `GND` |
| Front-middle JS40F | `D14` | `5V`, common `GND` |
| Front-right JS40F | `D12` | `5V`, common `GND` |
| Hard-right JS40F | `D4` | `5V`, common `GND` |
| Front-middle ML1 line sensor | `A4` | `5V`, common `GND` |
| Rear-left QTR1A `OUT` | `A2` | `5V`, common `GND` |
| Rear-right QTR1A `OUT` | `A1` | `5V`, common `GND` |
| BNO055 `SDA` | `D2/SDA` on OLED/I2C header | `VCC/5V`, common `GND` |
| BNO055 `SCL` | `D3/SCL` on OLED/I2C header | same |
| Start/MicroStart | Built-in `D11` | idle LOW, active HIGH |
| Left motor | XMotion **Left Motor** high-current output | internally controlled by `D9 PWM`, `D5 DIR` |
| Right motor | XMotion **Right Motor** high-current output | internally controlled by `D10 PWM`, `D13 DIR` |
| Battery | XMotion `8V-24V + / -` input | observe polarity; never connect here to a sensor |

`A1`, `A2`, and `A4` are sensor signal inputs; they do not connect to either
motor. The motors connect only to the large left/right motor output terminals.
Follow the printed XMotion pin label at the terminal/header rather than counting
connector positions from a photograph.

The assembled robot was tested and both installed motor polarities are opposite
the raw XMotion direction convention. All three current sketches therefore set
`LEFT_INVERTED=true` and `RIGHT_INVERTED=true`; a positive software command now
means physical forward without rewiring the motor terminals.
