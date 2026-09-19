// Make PlatformIO's dependency finder discover ESP32's built-in Preferences
// library, which the single-file sketch uses for line calibration persistence.
#include "../common/line_calibration.hpp"
// Compile-check the single-file Arduino sketch with the same ESP32 Arduino core.
#include "../../arduino/XumoStandalone/XumoStandalone.ino"
