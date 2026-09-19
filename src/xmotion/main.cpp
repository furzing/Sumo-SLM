#include <Arduino.h>
#include "policy.hpp"
#include "runtime.hpp"

// ESP32-S3 strategy/sensor brain. Motor commands go as 250 Hz binary packets
// over a level-shifted UART link to the XMotion Mega bridge firmware.
namespace {
xumo::RulesPolicy policy;
xumo::RobotRuntime robot(policy);
}

void setup() { robot.begin(); }
void loop() { robot.service(); }
