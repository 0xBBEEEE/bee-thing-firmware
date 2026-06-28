#if defined(BEE_SENSOR_FIXED_WEIGHT)

#include "sensors/FixedWeightSensor.h"

namespace bee_thing {

FixedWeightSensor::FixedWeightSensor(double weightKg) : weightKg_(weightKg) {}

const char* FixedWeightSensor::name() const {
  return "fixed_weight";
}

bool FixedWeightSensor::begin() {
  return true;
}

SensorResult FixedWeightSensor::read() {
  ReadingSet readings;
  readings.weightKg = weightKg_;
  return SensorResult::success(readings);
}

}  // namespace bee_thing

#endif
