#pragma once

namespace bee_thing {

// Linear conversion used by load-cell style sensors.
//
// The calibration is intentionally generic: HX711 is the first user, but any
// raw sensor that maps to calibrated units through a tare and scale factor can
// reuse it.
class LinearCalibration {
 public:
  // scaleFactor is the raw counts per target unit. tareOffset is the raw value
  // measured with no load.
  constexpr LinearCalibration(double scaleFactor, double tareOffset) : scaleFactor_(scaleFactor), tareOffset_(tareOffset) {}

  // Convert a raw sensor value into calibrated units. A zero scale factor
  // returns 0 in the implementation to avoid dividing by zero.
  [[nodiscard]] double rawToUnits(double rawValue) const;
  [[nodiscard]] double scaleFactor() const;
  [[nodiscard]] double tareOffset() const;

 private:
  double scaleFactor_;
  double tareOffset_;
};

}  // namespace bee_thing
