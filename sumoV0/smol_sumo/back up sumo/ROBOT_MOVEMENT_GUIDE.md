# Sumo Robot Movement Strategies Guide

## Motor Configuration
- **front_left, front_right**: Front wheels (left/right)
- **back_left, back_right**: Back wheels (left/right)
- **Motor Values**: -255 to +255 (negative = reverse, positive = forward)

## Strategy Movements

### 1. 🔴 EMERGENCY_RETREAT
**Priority**: HIGHEST - Safety first!
**When**: Edge detected (any edge sensor = 1)
**Movement**: Move away from the detected edge as fast as possible

| Edge Direction | Motor Commands | Movement |
|----------------|----------------|----------|
| **Front Edge** | FL:-255, FR:-255, BL:-255, BR:-255 | Move backward (all wheels reverse) |
| **Back Edge** | FL:+255, FR:+255, BL:+255, BR:+255 | Move forward (all wheels forward) |
| **Left Edge** | FL:+255, FR:-255, BL:+255, BR:-255 | Move right (turn right) |
| **Right Edge** | FL:-255, FR:+255, BL:-255, BR:+255 | Move left (turn left) |

### 2. 🟡 STABILIZE
**Priority**: HIGHEST - Must stabilize before any other action
**When**: Robot spinning (gyro_z > 100)
**Movement**: Stop all movement to regain control

| Motor Commands | Movement |
|----------------|----------|
| FL:0, FR:0, BL:0, BR:0 | Complete stop (all wheels stop) |

### 3. 🟠 EDGE_AVOIDANCE
**Priority**: HIGH - Avoid edge while dealing with opponent
**When**: Opponent behind + edge nearby
**Movement**: Turn away from edge while avoiding opponent

| Edge Direction | Motor Commands | Movement |
|----------------|----------------|----------|
| **Front Edge** | FL:-200, FR:-150, BL:-200, BR:-150 | Move backward, slight right turn |
| **Left Edge** | FL:+200, FR:+100, BL:+200, BR:+100 | Move forward, slight right turn |
| **Right Edge** | FL:+100, FR:+200, BL:+100, BR:+200 | Move forward, slight left turn |
| **Back Edge** | FL:+200, FR:+200, BL:+200, BR:+200 | Move forward (away from back edge) |

### 4. 🔵 COUNTER_ATTACK
**Priority**: MEDIUM - Sharp defensive counter
**When**: Opponent behind + no edge danger
**Movement**: Sharp forward attack with tactical positioning

| Opponent Direction | Motor Commands | Movement |
|-------------------|----------------|----------|
| **Directly Behind** | FL:+255, FR:+255, BL:+220, BR:+220 | Sharp forward attack |
| **Behind Left** | FL:+255, FR:+200, BL:+220, BR:+180 | Forward attack with right turn |
| **Behind Right** | FL:+200, FR:+255, BL:+180, BR:+220 | Forward attack with left turn |

### 5. 🟢 TACTICAL_POSITIONING (SMART)
**Priority**: MEDIUM - Intelligent positioning against stronger opponents
**When**: Being pushed back OR medium distance opponent
**Movement**: Smart positioning to avoid head-to-head and get behind opponent

| Scenario | Motor Commands | Movement |
|----------|----------------|----------|
| **Being Pushed (Front)** | FL:-180, FR:+180, BL:-180, BR:+180 | Sharp turn to get behind opponent |
| **Being Pushed (Left)** | FL:+200, FR:-200, BL:+200, BR:-200 | Sharp right turn to get behind |
| **Being Pushed (Right)** | FL:-200, FR:+200, BL:-200, BR:+200 | Sharp left turn to get behind |
| **Being Pushed (Behind)** | FL:+200, FR:-200, BL:+200, BR:-200 | Sharp turn to face opponent |
| **Normal Positioning** | FL:+200, FR:+200, BL:+200, BR:+200 | Move forward for optimal position |

### 6. 🔴 AGGRESSIVE_ATTACK
**Priority**: MEDIUM - Push opponent out
**When**: Close opponent (IR > 0.7) + stable + not being pushed
**Movement**: Full power forward to push opponent out

| Motor Commands | Movement |
|----------------|----------|
| FL:+255, FR:+255, BL:+255, BR:+255 | Full power forward (all wheels max speed) |

### 7. 🔍 SEARCH_PATTERN
**Priority**: LOW - Find opponent
**When**: No opponent detected (max IR < 0.3)
**Movement**: Spin in place to search for opponent

| Motor Commands | Movement |
|----------------|----------|
| FL:+150, FR:-150, BL:+150, BR:-150 | Spin left (clockwise from above) |

## Movement Patterns Explained

### Forward Movement
- **All wheels positive**: Robot moves forward
- **Higher values**: Faster movement
- **255**: Maximum speed forward

### Backward Movement
- **All wheels negative**: Robot moves backward
- **-255**: Maximum speed backward

### Turning
- **Left wheels positive, right wheels negative**: Turn right
- **Right wheels positive, left wheels negative**: Turn left
- **Different speeds**: Gradual turns

### Spinning
- **Diagonal opposite wheels**: Robot spins in place
- **Search pattern**: Continuous left spin to find opponent

## Smart Strategies for Competitive Advantage

### 🧠 Intelligent Positioning
- **Avoid Head-to-Head**: When being pushed by stronger opponent, turn away to get behind them
- **Sharp Turns**: Use maximum motor differences for quick direction changes
- **Edge Awareness**: Sharper turns when near edges to avoid elimination

### 🎯 Tactical Advantages
- **Counter Attack**: Sharp forward movement with directional turns based on opponent position
- **Edge Avoidance**: Sharp turns away from edges while maintaining opponent awareness
- **Smart Retreat**: Different retreat patterns based on edge direction and opponent position

## Safety Priorities

1. **STABILIZE** - Stop spinning (highest priority)
2. **EMERGENCY_RETREAT** - Sharp retreat from edges
3. **EDGE_AVOIDANCE** - Sharp turns to avoid edges while fighting
4. **TACTICAL_POSITIONING** - Smart positioning against stronger opponents
5. **COUNTER_ATTACK** - Sharp defensive counter with positioning
6. **AGGRESSIVE_ATTACK** - Push opponent out
7. **SEARCH_PATTERN** - Find opponent

## Real-World Considerations

- **Motor wear**: Varying speeds reduce wear on specific motors
- **Battery life**: Lower speeds for non-critical movements
- **Traction**: Different wheel speeds help with traction
- **Momentum**: Gradual changes prevent sudden stops/starts
- **Ring awareness**: Always prioritize staying in the ring

## Example Scenarios

### Scenario 1: Opponent Close in Front
- **Sensors**: IR front = 0.85, no edge, stable
- **Decision**: AGGRESSIVE_ATTACK
- **Movement**: Full power forward (255, 255, 255, 255)

### Scenario 2: Spinning Near Edge
- **Sensors**: Gyro = 150, edge front = 1
- **Decision**: STABILIZE (priority over edge)
- **Movement**: Stop all motors (0, 0, 0, 0)

### Scenario 3: Opponent Behind + Edge Left
- **Sensors**: IR back = 0.4, edge left = 1
- **Decision**: EDGE_AVOIDANCE
- **Movement**: Turn right away from edge (200, 100, 200, 100)

### Scenario 4: No Opponent Detected
- **Sensors**: All IR < 0.3, no edge, stable
- **Decision**: SEARCH_PATTERN
- **Movement**: Spin left to search (150, -150, 150, -150)
