#pragma once

#include "bee_thing/core/Sensor.h"

namespace bee_thing {

class FixedWeightSensor final : public Sensor {
 public:
  explicit FixedWeightSensor(double weightKg);

  [[nodiscard]] const char* name() const override;
  [[nodiscard]] bool begin() override;
  [[nodiscard]] SensorResult read() override;

 private:
  double weightKg_;
};

}  // namespace bee_thing
