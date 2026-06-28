#pragma once

#include <string>

#include "bee_thing/core/Reading.h"

namespace bee_thing {

// Result of one sensor read. A failed read should include a short message that
// is safe to print over serial.
struct SensorResult {
  bool ok;
  ReadingSet readings;
  std::string error;

  [[nodiscard]] static SensorResult success(ReadingSet readings);
  [[nodiscard]] static SensorResult failure(std::string error);
};

class Sensor {
 public:
  virtual ~Sensor() = default;

  // Stable short name used for diagnostics and future module registries.
  [[nodiscard]] virtual const char* name() const = 0;

  // Initialize hardware resources. This is called once per wake cycle before
  // any read attempt.
  [[nodiscard]] virtual bool begin() = 0;

  // Return normalized readings. Implementations should keep hardware-specific
  // units and conversion details out of the core.
  [[nodiscard]] virtual SensorResult read() = 0;
};

}  // namespace bee_thing
