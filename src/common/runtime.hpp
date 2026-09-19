#pragma once

#include <Arduino.h>
#include "edge_escape.hpp"
#include "line_calibration.hpp"
#include "motor_driver.hpp"
#include "policy.hpp"
#include "sensors.hpp"
#include "situation_estimator.hpp"

namespace xumo {

class RobotRuntime {
 public:
  explicit RobotRuntime(DecisionPolicy& policy);
  void begin();
  void service();

 private:
  static void imuTaskEntry(void* context);
  static void tofTaskEntry(void* context);
  static void controlTaskEntry(void* context);
  void imuTask();
  void tofTask();
  void controlTask();
  bool runEnabled() const;
  void printHeader();
  void printLatest();
  void handleConsole();

  DecisionPolicy& policy_;
  Sensors sensors_;
  MotorDriver motors_;
  LineCalibration lineCalibration_;
  SituationEstimator estimator_;
  EdgeEscape edgeEscape_;

  volatile bool maintenance_ = false;
  bool logging_ = false; // Never stream serial CSV by default during a match.
  bool headerPrinted_ = false;
  uint32_t lastLogMs_ = 0;
  bool runRequested_ = false;
  uint32_t startReadyAtMs_ = 0;
  portMUX_TYPE latestMux_ = portMUX_INITIALIZER_UNLOCKED;
  SensorFrame latestFrame_{};
  Situation latestSituation_{};
  MotorCommand latestCommand_{};
};

} // namespace xumo
