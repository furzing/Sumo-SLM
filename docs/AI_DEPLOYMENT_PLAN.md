# AI deployment plan: tactical learner behind a hard safety controller

The model will not directly produce raw PWM values. It will select a **tactic**
at 50 Hz; the deterministic 1 kHz controller continues to apply motor ramps,
hard stops, and edge escape. This makes the learned part useful without ever
allowing a bad prediction to drive over the white ring border.

## Model input

Log and normalize the last 8 samples (160 ms) of these 18 features:

- four calibrated line-sensor values
- four IR bits
- ToF distance, valid bit, and age
- forward/left/up acceleration
- yaw rate
- left/right applied motor command
- current rule labels: opponent sector, range, contact, and push direction

The runtime already exposes these raw inputs and labels in its CSV stream. A
dataset row must additionally carry a video-verified outcome, not only the
rule controller's decision.

## Initial tactical output classes

The first model should choose one of six bounded requests:

| ID | Tactic | Motor request |
|---:|---|---|
| 0 | search left | rotate left at bounded search speed |
| 1 | search right | rotate right at bounded search speed |
| 2 | approach / center | limited straight approach |
| 3 | attack straight | full forward only when sensors confirm |
| 4 | curve left | bounded left tracking curve |
| 5 | curve right | bounded right tracking curve |

There is deliberately no `edge escape` class. Edge escape is a 1 kHz hardware
safety reflex and always overrides the model. Breaking contact also remains
rules-based until it has enough deliberately recorded push scenarios.

## Dataset protocol

Record real sensor logs plus overhead video for each run. Include at least:

- all start orientations and both search directions
- opponent centered, left, right, crossing, and temporarily absent
- white-border approaches at each corner and while turning
- front, left, and right impacts against lighter and heavier opponents
- losing pushes, sideways pushes, and opponent slips/disengages
- bright ambient light, dim light, reflective opponent surfaces, and people
  around the ring

For every 160 ms decision window, assign `chosen_tactic` and one outcome at
300 ms: `safe`, `opponent_reacquired`, `improved_position`, `ringout_risk`, or
`lost_contact`. Never train a model to imitate frames that lead to
`ringout_risk`.

## Model and acceptance gate

Start with a small INT8 temporal convolution network: 8 x 18 input, two
depthwise-separable 1-D convolution blocks, then a 6-class head. Keep the
model under roughly 60 KB and target inference below 2 ms on the S3. This is a
starting budget, not a claim until measured on the physical board.

Before enabling it in a match, it must pass all of these:

1. 100% edge-reflex safety in replay and hardware tests.
2. It falls back to rules when confidence is below a calibrated threshold or
   any sensor is stale/invalid.
3. It shows a measurable improvement over the rules baseline on held-out full
   matches, not merely on shuffled CSV rows.
4. Its on-board 99th-percentile inference time is below 2 ms, with serial
   logging disabled.

Until those gates pass, `XumoAI` intentionally runs `ai-fallback-rules`.
