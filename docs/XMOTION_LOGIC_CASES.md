# XMotion rules: every sensor case and motor response

This document matches `arduino/XMotionMatchFull/XMotionMatchFull.ino`.
Motor commands are `{left, right}` from `-255` to `+255`; positive is forward
after `LEFT_INVERTED` and `RIGHT_INVERTED` have been verified with the wheels raised.

## Actual sensor layout

| Sensor | Meaning | XMotion pin |
|---|---|---|
| `IFL` | Front-left opponent IR | `D1` |
| `IFC` | Front-middle opponent IR | `D14` |
| `IFR` | Front-right opponent IR | `D12` |
| `IL` | Hard-left opponent IR | `D0` |
| `IR` | Hard-right opponent IR | `D4` |
| `LFC` | Front-middle ML1 white-line sensor | `A4` |
| `LRL` | Rear-left white-line sensor | `A2` |
| `LRR` | Rear-right white-line sensor | `A1` |

There is no rear opponent IR. Line coverage is front-middle plus both rear corners.

## Decision priority

1. START inactive, calibration invalid, or five-second countdown: `{0,0}`.
2. Any of the three line sensors sees white: edge escape overrides everything.
3. An active push escape completes its turn and dash unless a line sensor interrupts it.
4. Confirmed impact, side push, unexpected yaw, or sustained front contact starts an escape.
5. Otherwise the five filtered IR sensors select attack, tracking, or search.

## Line readings and calibration

The front sensor is an ML1 and the two rear sensors are QTR1A boards. The
controller stores an independent black value `B` and white value `W` for each,
so their different raw ranges and polarities do not need to match.

- White-enter threshold: `W + 0.35 * (B-W)`.
- White-clear threshold: `W + 0.58 * (B-W)`.
- Comparisons reverse automatically if the analogue polarity is reversed.
- All three sensors require `abs(B-W) >= 40` and completed black/white captures.
- Invalid calibration prevents START from arming.

Use `B` with all sensors over black. For the real white border, use `1` for
front-middle, `2` for rear-left, and `3` for rear-right. `W` is an optional
all-at-once white capture when a sufficiently large matching surface exists.

### Every line-sensor combination

| `LFC` | `LRL` | `LRR` | Meaning | Left motor | Right motor |
|---:|---:|---:|---|---:|---:|
| 0 | 0 | 0 | All sensors safely on black; continue other rules | policy | policy |
| 1 | 0 | 0 | Front-middle at white edge; reverse straight | -255 | -255 |
| 0 | 1 | 0 | Rear-left at white edge; forward curve right | +255 | +125 |
| 0 | 0 | 1 | Rear-right at white edge; forward curve left | +125 | +255 |
| 0 | 1 | 1 | Both rear sensors at white edge; forward straight | +255 | +255 |
| 1 | 1 | 0 | Front and rear-left unsafe; rotate right in place | +180 | -180 |
| 1 | 0 | 1 | Front and rear-right unsafe; rotate left in place | -180 | +180 |
| 1 | 1 | 1 | All line sensors white/off-ring; safest response | 0 | 0 |

After returning to black, the escape continues for 65 ms and then rotates away
for 100 ms. Any new line detection immediately replaces the current command.

The center sensor now protects a straight forward attack. A diagonal approach
can still put a front corner over the border before the center sensor reaches
white; complete forward coverage requires front-left and front-right sensors.

## IR filtering

Each JS40F is sampled every 1 ms with a score from 0 to 4. Detection adds one,
clear subtracts one, true begins at score 3, and false returns at score 1. This
rejects a one-sample glitch while normally responding in about 3 ms.

## Every forward-IR combination

The three front readings are evaluated before the two side readings.

| `IFL` | `IFC` | `IFR` | Interpretation | Left motor | Right motor |
|---:|---:|---:|---|---:|---:|
| 0 | 0 | 0 | No forward target; evaluate side sensors | side/search policy | side/search policy |
| 1 | 0 | 0 | Target front-left only; hard curve left | +78 | +210 |
| 0 | 1 | 0 | Target centered | +255 | +255 |
| 0 | 0 | 1 | Target front-right only; hard curve right | +210 | +78 |
| 1 | 1 | 0 | Target spans left and center; gentle curve left | +165 | +255 |
| 0 | 1 | 1 | Target spans center and right; gentle curve right | +255 | +165 |
| 1 | 0 | 1 | Both corners see a wide/close centered target | +255 | +255 |
| 1 | 1 | 1 | Target fills the forward view | +255 | +255 |

If any front IR is active, its forward direction takes priority over the side
IR search direction. Side readings are still used by the push-escape logic.

## Side-IR cases when no front IR is active

| `IL` | `IR` | Interpretation | Left motor | Right motor |
|---:|---:|---|---:|---:|
| 0 | 0 | No opponent; search in last known direction | +/-145 | opposite |
| 1 | 0 | Opponent on left; rotate left | -145 | +145 |
| 0 | 1 | Opponent on right; rotate right | +145 | -145 |
| 1 | 1 | Ambiguous/wide side detection; rotate slowly in last direction | +/-110 | opposite |

There is no rear opponent sensor. If the opponent is directly behind and
outside the side sensors' view, the robot continues its remembered search turn
until a side or front sensor acquires it.

## IMU and push cases

The BNO055 convention is `+X` forward, `+Y` left, and positive `GZ` turning
left/counter-clockwise. Readings are sampled at 100 Hz and filtered with
`alpha=0.35`. Evidence adds 2 to a score and missing evidence subtracts 1; a
score of 6 triggers, normally requiring about 30 ms of consistent readings.
Data older than 60 ms is ignored.

| Situation | Required evidence | Turn for 180 ms | Dash for 220 ms |
|---|---|---|---|
| Front impact | Any front IR, previous motors both `>150`, `AX < -1.6 m/s²` | Choose free side / oppose yaw | `{+220,+220}` |
| Pushed from right | `IR` and `AY > +1.2 m/s²` | `{-80,+240}` left turn | `{+220,+220}` |
| Pushed from left | `IL` and `AY < -1.2 m/s²` | `{+240,-80}` right turn | `{+220,+220}` |
| Unexpected yaw | Any front IR, straight forward intent, `abs(GZ)>120 deg/s` | Turn opposite measured yaw | `{+220,+220}` |
| Possible stalemate | At least two of `IFL/IFC/IFR` for 900 ms while both motors are `>150` | Choose free side / alternate | `{+220,+220}` |

When only the right side is occupied, a front escape turns left. When only the
left side is occupied, it turns right. Otherwise it turns opposite the measured
yaw, or alternates direction if yaw is small. A 450 ms cooldown follows the dash.

“Possible stalemate” is deliberately a heuristic. Without wheel encoders or
motor-current sensing, the IMU cannot prove that a motionless opposing robot is
stronger; the timeout simply prevents endless straight pushing.

## Sensor failure behavior

- One or two failed BNO reads do not add push evidence.
- Three failures mark the data unhealthy and clear stale acceleration/gyro values.
- Ten failures mark the BNO disconnected. It is reconfigured only while START
  is inactive, so setup delays never freeze a live match.
- Without the BNO, rear-edge and IR attack/tracking rules remain operational;
  only acceleration/yaw push detection is lost. The 900 ms contact timeout remains.
- Invalid three-sensor line calibration always prevents the motors from arming.
