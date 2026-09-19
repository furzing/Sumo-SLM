// Arduino IDE compiles this one translation unit, avoiding a second copy of
// the safety-critical controller.
#include "../../../../src/common/motor_driver.cpp"
#include "../../../../src/common/line_calibration.cpp"
#include "../../../../src/common/sensors.cpp"
#include "../../../../src/common/situation_estimator.cpp"
#include "../../../../src/common/edge_escape.cpp"
#include "../../../../src/common/policy.cpp"
#include "../../../../src/common/runtime.cpp"
