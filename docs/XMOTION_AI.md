# XMotion Hybrid AI v1

## What to upload

Open `arduino/XMotionMatchAI/XMotionMatchAI.ino` in Arduino IDE. Keep
`xmotion_nn_model.h` in the same folder. Select **Arduino Leonardo**, select the
XMotion USB port, and upload. The sketch has no third-party library dependency.

The wiring and line calibration are unchanged from the no-IMU version:

- IR: D0 hard-left, D1 front-left, D14 front-middle, D12 front-right, D4 hard-right.
- Lines: A4 front-middle, A2 rear-left, A1 rear-right.
- Motors: left PWM D9 / direction D5; right PWM D10 / direction D13.
- Start: D11 active HIGH; accepted start waits five seconds.
- Calibration: place all sensors over black and send `B`; place each line sensor
  over white and send `1` (front), `2` (rear-left), `3` (rear-right), then `P`.

## Runtime design

The line-sensor edge escape is a deterministic, highest-priority safety layer.
The neural model sees five filtered IR confidence scores, last-seen direction,
and continuous-front-contact time. It selects one of eleven tactics. A low logit
margin invokes the deterministic fallback policy. The model cannot command
motors directly and cannot suppress an edge escape.

```mermaid
flowchart LR
  IR[5 filtered IR scores] --> Q[7 signed Q7 inputs]
  MEM[Last-seen direction] --> Q
  TIME[Front-contact time] --> Q
  Q --> H[Dense 12 + ReLU\nint8 weights / int16 activation]
  H --> O[Dense 11 logits\nint8 weights / int32 accumulator]
  O --> G{Margin gate}
  G -->|confident| T[Bounded tactic mapping]
  G -->|uncertain| R[Deterministic fallback]
  LINE[3 calibrated line sensors] --> S[Hard edge-safety override]
  T --> A[Motor arbitration]
  R --> A
  S --> A
  A --> M[Left and right motor PWM]
```

## Model size and validation

- Architecture: 7 inputs -> 12 ReLU units -> 11 tactic logits.
- Parameters: 239 total; 216 multiply-accumulates per inference.
- Quantization: int8 inputs and weights, int16 hidden activation, int32 biases
  and accumulators; no floating-point operations at inference.
- Model arithmetic storage: 216 bytes of weights + 92 bytes of biases.
- Working activation RAM: 31 bytes.
- Data: 6,600 generated, balanced tactical scenarios with IR dropout/spike
  augmentation; 4,620 train, 990 validation, 990 held-out test.
- Quantized validation accuracy: 98.59%; macro F1: 98.59%.
- Quantized held-out test accuracy: 98.38%; macro F1: 98.40%.
- Confidence-gated test coverage: 94.24%; accuracy when accepted: 99.25%.
- BREAK_LEFT and BREAK_RIGHT test recall: 100% each.

These metrics validate the generated scenario-label pipeline only. They do not
measure real-ring accuracy or win probability. Collect real logs before tuning
or claiming field performance. Edge safety is separately guaranteed by the
deterministic priority path, subject to correct line calibration and hardware.

## Reproduce training

Run `node tools/train_xmotion_nn.js`. It deterministically regenerates the data,
trains the model, evaluates float and integer inference, and writes both model
headers. Detailed outputs are in `ai_model/validation_metrics.json`,
`ai_model/confusion_matrix.csv`, and `ai_model/training_history.csv`.

Serial command `L` enables a 50 Hz log with `nn_tactic` and `nn_margin` columns.
Those logs are the bridge to the next version trained on the real robot.
