#if defined(BEE_SENSOR_HX711)

#include "sensors/Hx711Sensor.h"

namespace bee_thing {

Hx711Sensor::Hx711Sensor(std::uint8_t dataPin, std::uint8_t clockPin, LinearCalibration calibration)
    : dataPin_(dataPin), clockPin_(clockPin), calibration_(calibration), hx711_() {}

const char* Hx711Sensor::name() const {
  return "hx711";
}

bool Hx711Sensor::begin() {
  hx711_.begin(dataPin_, clockPin_);
  return true;
}

SensorResult Hx711Sensor::read() {
  // The HX711 needs to signal readiness before a stable average can be read.
  if (!hx711_.is_ready()) {
    return SensorResult::failure("hx711 is not ready");
  }

  // Average raw counts, apply calibration, and expose only normalized weight.
  const long rawValue = hx711_.read_average(10);
  ReadingSet readings;
  readings.weightKg = calibration_.rawToUnits(static_cast<double>(rawValue));
  return SensorResult::success(readings);
}

}  // namespace bee_thing

#endif
