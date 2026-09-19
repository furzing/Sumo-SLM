#include <XumoCore.h>

namespace {
xumo::RulesPolicy policy;
xumo::RobotRuntime robot(policy);
}

void setup() { robot.begin(); }
void loop() { robot.service(); }
