#include "line_calibration.hpp"

#include "../../include/xumo_config.hpp"

namespace xumo {

void LineCalibration::begin() {
  preferences_.begin("xumo-line", false);
  for (uint8_t i = 0; i < 4; ++i) {
    char blackKey[4];
    char whiteKey[4];
    snprintf(blackKey, sizeof(blackKey), "b%u", i);
    snprintf(whiteKey, sizeof(whiteKey), "w%u", i);
    black_[i] = preferences_.getUShort(blackKey, config::DEFAULT_LINE_BLACK);
    white_[i] = preferences_.getUShort(whiteKey, config::DEFAULT_LINE_WHITE);
  }
}

uint8_t LineCalibration::pinFor(uint8_t index) const {
  constexpr uint8_t pins[4] = {
      config::PIN_LINE_FRONT_LEFT,
      config::PIN_LINE_FRONT_RIGHT,
      config::PIN_LINE_REAR_LEFT,
      config::PIN_LINE_REAR_RIGHT,
  };
  return pins[index];
}

void LineCalibration::capture(bool black) {
  uint32_t sums[4]{};
  constexpr uint16_t samples = 500;
  for (uint16_t sample = 0; sample < samples; ++sample) {
    for (uint8_t i = 0; i < 4; ++i) sums[i] += analogRead(pinFor(i));
    delay(2);
  }

  for (uint8_t i = 0; i < 4; ++i) {
    const uint16_t average = static_cast<uint16_t>(sums[i] / samples);
    char key[4];
    snprintf(key, sizeof(key), "%c%u", black ? 'b' : 'w', i);
    if (black) black_[i] = average;
    else white_[i] = average;
    preferences_.putUShort(key, average);
  }
}

void LineCalibration::captureBlack() { capture(true); }
void LineCalibration::captureWhite() { capture(false); }

bool LineCalibration::updateWhite(uint8_t index, uint16_t raw) {
  const int32_t white = white_[index];
  const int32_t span = static_cast<int32_t>(black_[index]) - white;
  if (abs(span) < 200) return onWhite_[index]; // Bad calibration: preserve previous safe state.

  // Some line modules increase on white and others decrease. Calibrate both
  // surfaces and accept either polarity instead of assuming a specific ML1 lot.
  const int32_t trigger = white + (span * 35) / 100;
  const int32_t clear = white + (span * 58) / 100;
  if (span > 0) {
    if (!onWhite_[index] && raw <= trigger) onWhite_[index] = true;
    else if (onWhite_[index] && raw >= clear) onWhite_[index] = false;
  } else {
    if (!onWhite_[index] && raw >= trigger) onWhite_[index] = true;
    else if (onWhite_[index] && raw <= clear) onWhite_[index] = false;
  }
  return onWhite_[index];
}

EdgeState LineCalibration::classify(const SensorFrame& frame) {
  const bool fl = updateWhite(0, frame.lineFrontLeft);
  const bool fr = updateWhite(1, frame.lineFrontRight);
  const bool rl = updateWhite(2, frame.lineRearLeft);
  const bool rr = updateWhite(3, frame.lineRearRight);
  const uint8_t count = fl + fr + rl + rr;
  if (count == 0) return EdgeState::Clear;
  if (fl && fr && !rl && !rr) return EdgeState::FrontBoth;
  if (rl && rr && !fl && !fr) return EdgeState::RearBoth;
  if (count > 1) return EdgeState::Multiple;
  if (fl) return EdgeState::FrontLeft;
  if (fr) return EdgeState::FrontRight;
  if (rl) return EdgeState::RearLeft;
  return EdgeState::RearRight;
}

void LineCalibration::print(Stream& out) const {
  out.println("sensor,black,white");
  constexpr const char* names[4] = {"front_left", "front_right", "rear_left", "rear_right"};
  for (uint8_t i = 0; i < 4; ++i) {
    out.printf("%s,%u,%u\n", names[i], black_[i], white_[i]);
  }
}

} // namespace xumo
