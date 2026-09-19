# Logged data and numeric labels

The firmware emits one CSV row every 20 ms during development. Inputs retain their raw values; labels are the real-time baseline controller's interpretation.

## Numeric enums

### `edge`

| Value | Meaning |
|---:|---|
| 0 | Clear |
| 1 | Front-left |
| 2 | Front-right |
| 3 | Front-both |
| 4 | Rear-left |
| 5 | Rear-right |
| 6 | Rear-both |
| 7 | Multiple/crossed geometry |

### `opponent`

| Value | Meaning |
|---:|---|
| 0 | None |
| 1 | Front |
| 2 | Front-left |
| 3 | Front-right |
| 4 | Left |
| 5 | Right |
| 6 | Ambiguous |

### `range`

| Value | Meaning |
|---:|---|
| 0 | Invalid/no usable ToF |
| 1 | Contact |
| 2 | Near |
| 3 | Mid |
| 4 | Far candidate |

### `contact`

| Value | Meaning |
|---:|---|
| 0 | No contact |
| 1 | Impact |
| 2 | Attacking/contact expected |
| 3 | Losing push |
| 4 | Side push |
| 5 | Uncontrolled rotation |

### `push`

| Value | Meaning |
|---:|---|
| 0 | None |
| 1 | Backward |
| 2 | Left |
| 3 | Right |
| 4 | Rotating left |
| 5 | Rotating right |

### `action`

| Value | Meaning |
|---:|---|
| 0 | Stop |
| 1 | Search left |
| 2 | Search right |
| 3 | Track left |
| 4 | Track right |
| 5 | Attack straight |
| 6 | Attack curve left |
| 7 | Attack curve right |
| 8 | Break contact left |
| 9 | Break contact right |
| 10 | Edge escape |
| 11 | Recovery turn |

These online labels are useful for debugging and imitation-learning bootstrapping, but they are not final truth. Training datasets should add externally verified outcome labels such as `edge_cleared_after_300ms`, `ringout`, `opponent_reacquired`, and `maneuver_success`.

