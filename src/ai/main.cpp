#include <Arduino.h>
#include "policy.hpp"
#include "runtime.hpp"

// This is intentionally a separate firmware target. Until a trained and
// validated INT8 model is integrated, AiPolicy reports ai-fallback-rules and
// executes the deterministic policy. Edge safety never depends on the model.
namespace {
xumo::AiPolicy policy;
xumo::RobotRuntime robot(policy);
}

void setup() { robot.begin(); }
void loop() { robot.service(); }

