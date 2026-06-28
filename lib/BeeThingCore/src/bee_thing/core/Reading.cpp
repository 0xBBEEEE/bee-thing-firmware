#include "bee_thing/core/Reading.h"

namespace bee_thing {

bool ReadingSet::hasAnyMeasurement() const {
  return weightKg.has_value() || temperatureC.has_value() || humidityPct.has_value() || batteryPct.has_value() ||
         batteryVoltageV.has_value();
}

void ReadingSet::mergeFrom(const ReadingSet& other) {
  if (other.weightKg.has_value()) {
    weightKg = other.weightKg;
  }
  if (other.temperatureC.has_value()) {
    temperatureC = other.temperatureC;
  }
  if (other.humidityPct.has_value()) {
    humidityPct = other.humidityPct;
  }
  if (other.batteryPct.has_value()) {
    batteryPct = other.batteryPct;
  }
  if (other.batteryVoltageV.has_value()) {
    batteryVoltageV = other.batteryVoltageV;
  }
}

}  // namespace bee_thing
