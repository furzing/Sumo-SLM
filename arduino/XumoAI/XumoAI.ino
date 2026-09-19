#include <XumoCore.h>

namespace {
xumo::AiPolicy policy;
xumo::RobotRuntime robot(policy);
}

void setup() { robot.begin(); }
void loop() { robot.service(); }
