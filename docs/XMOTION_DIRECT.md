# XMotion Mega V2 current firmware

The previous four-line/four-IR direct sketch is obsolete because it does not
match the robot's current sensors or pin assignments. Do not flash it.

Use one of the three current Arduino Leonardo sketches described in
`docs/XMOTION_FIRMWARE_VERSIONS.md`:

- `XMotionMatchFull` for the normal competition build.
- `XMotionMatchNoIMU` for the competition fallback without BNO055 decisions.
- `XMotionBenchIROnly` only for contained bench diagnosis.

The authoritative wiring diagram is `docs/XMOTION_PIN_MAP.md`. The current
layout has five opponent IR sensors on D0, D1, D4, D12, and D14, plus line
sensors on A4, A2, and A1.

The superseded sketch was moved to
`arduino/legacy/XMotionRulesOnly_OBSOLETE/` so it cannot be confused with a
current match version.
