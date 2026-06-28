#pragma once

#include <cstdint>

#include <HX711.h>

#include "bee_thing/core/Calibration.h"
#include "bee_thing/core/Sensor.h"

namespace bee_thing {

// HX711-backed load-cell sensor.
//
// The class converts raw ADC counts into normalized weight readings through the
// shared LinearCalibration object so the rest of the firmware never sees HX711
// units.
class Hx711Sensor final : public Sensor {
 public:
  Hx711Sensor(std::uint8_t dataPin, std::uint8_t clockPin, LinearCalibration calibration);

  [[nodiscard]] const char* name() const override;
  [[nodiscard]] bool begin() override;
  [[nodiscard]] SensorResult read() override;

 private:
  // GPIO pins connected to the HX711 DOUT and SCK lines.
  std::uint8_t dataPin_;
  std::uint8_t clockPin_;

  // Runtime calibration loaded from config storage.
  LinearCalibration calibration_;

  // Arduino HX711 driver instance.
  HX711 hx711_;
};

}  // namespace bee_thing
