# AI tactic-selection concept

These files visualize the planned ML workflow. They have not been trained from
recorded robot data and are not a deployable firmware model.

`training_data.csv` contains 880 balanced scenario rows covering eleven
tactics. Each row contains five IR states, three line states, encoded last-seen
direction, contact duration, label, and train/validation split. The production
dataset will contain time-stamped examples from the installed sensors,
including repeated trials, failures, and different opponents.

`tactic_model_int8.json` is a concrete quantized nearest-prototype classifier.
It uses seven tactical inputs, 31 learned prototypes, and eleven output
classes. Its stored validation result is computed by the generator. It is
small enough to reproduce on a microcontroller, but hardware validation is
still required before it may control motors.

`safety_validation_data.csv` contains 105 edge cases. These rows validate the
deterministic safety override and are deliberately excluded from tactical
model training.

`../tools/generate_ai_concept.js` deterministically regenerates the dataset,
learns the prototypes, evaluates the validation split, and exports the model.

The three line inputs are shown in the dataset to demonstrate the complete
state, but a deployed model must not control edge safety. Firmware should check
line sensors first and execute deterministic escape rules. Only when the robot
is safely on black may the model select an opponent tactic.

Example flow:

1. Read and filter sensors.
2. If any line sensor sees white, bypass the model and escape.
3. Otherwise normalize and quantize the seven tactical inputs.
4. Compare the input with the stored INT8 prototypes.
5. Select the tactic belonging to the closest valid prototype.
6. If confidence is low or inference fails, use the deterministic IR policy.
