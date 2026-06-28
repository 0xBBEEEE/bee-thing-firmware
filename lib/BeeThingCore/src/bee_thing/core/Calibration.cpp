#include "bee_thing/core/Calibration.h"

namespace bee_thing {

double LinearCalibration::rawToUnits(double rawValue) const {
  if (scaleFactor_ == 0.0) {
    return 0.0;
  }
  return (rawValue - tareOffset_) / scaleFactor_;
}

double LinearCalibration::scaleFactor() const {
  return scaleFactor_;
}

double LinearCalibration::tareOffset() const {
  return tareOffset_;
}

}  // namespace bee_thing
