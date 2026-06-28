#pragma once

#include <cstdint>

#include "bee_thing/core/Sensor.h"

namespace bee_thing {

class Max17048BatterySensor final : public Sensor {
 public:
  Max17048BatterySensor(
      int sdaPin,
      int sclPin,
      int alternateSdaPin,
      int alternateSclPin,
      bool logReadings = true
  );

  [[nodiscard]] const char* name() const override;
  [[nodiscard]] bool begin() override;
  [[nodiscard]] SensorResult read() override;

 private:
  [[nodiscard]] bool readRegister(std::uint8_t registerAddress, std::uint16_t& value) const;
  [[nodiscard]] bool tryBeginBus(int sdaPin, int sclPin);

  int sdaPin_;
  int sclPin_;
  int alternateSdaPin_;
  int alternateSclPin_;
  bool available_;
  bool logReadings_;
};

}  // namespace bee_thing
