#pragma once

#include "../../include/xumo_types.hpp"

namespace xumo {

class DecisionPolicy {
 public:
  virtual ~DecisionPolicy() = default;
  virtual const char* name() const = 0;
  virtual MotorCommand decide(const SensorFrame& frame, const Situation& situation) = 0;
};

class RulesPolicy final : public DecisionPolicy {
 public:
  const char* name() const override { return "rules"; }
  MotorCommand decide(const SensorFrame& frame, const Situation& situation) override;

 private:
  MotorCommand startBreakContact(const Situation& situation, uint32_t nowMs);
  bool searchLeft_ = true;
  bool breakLeft_ = true;
  uint32_t breakUntilMs_ = 0;
};

class AiPolicy final : public DecisionPolicy {
 public:
  const char* name() const override { return modelReady_ ? "ai" : "ai-fallback-rules"; }
  MotorCommand decide(const SensorFrame& frame, const Situation& situation) override;
  bool modelReady() const { return modelReady_; }

 private:
  bool infer(const SensorFrame& frame, const Situation& situation, MotorCommand& output);
  bool modelReady_ = false; // Becomes true only after a validated INT8 model is integrated.
  RulesPolicy fallback_;
};

} // namespace xumo
