#include "bee_thing/core/Sensor.h"

#include <utility>

namespace bee_thing {

SensorResult SensorResult::success(ReadingSet readings) {
  return SensorResult{true, readings, ""};
}

SensorResult SensorResult::failure(std::string error) {
  return SensorResult{false, ReadingSet{}, std::move(error)};
}

}  // namespace bee_thing
