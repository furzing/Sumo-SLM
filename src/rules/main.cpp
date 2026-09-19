#include <Arduino.h>
#include "policy.hpp"
#include "runtime.hpp"

namespace {
xumo::RulesPolicy policy;
xumo::RobotRuntime robot(policy);
}

void setup() { robot.begin(); }
void loop() { robot.service(); }

