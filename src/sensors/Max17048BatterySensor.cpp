#if defined(BEE_SENSOR_MAX17048_BATTERY)

#include "sensors/Max17048BatterySensor.h"

#include <Arduino.h>
#include <Wire.h>

namespace bee_thing {
namespace {

constexpr std::uint8_t MAX17048_I2C_ADDRESS = 0x36;
constexpr std::uint8_t VCELL_REGISTER = 0x02;
constexpr std::uint8_t SOC_REGISTER = 0x04;
constexpr double VCELL_LSB_VOLTS = 0.000078125;
constexpr double SOC_LSB_PERCENT = 1.0 / 256.0;

void printHex16(std::uint16_t value) {
  if (value < 0x1000) {
    Serial.print('0');
  }
  if (value < 0x0100) {
    Serial.print('0');
  }
  if (value < 0x0010) {
    Serial.print('0');
  }
  Serial.print(value, HEX);
}

[[nodiscard]] double clampPercent(double value) {
  if (value < 0.0) {
    return 0.0;
  }
  if (value > 100.0) {
    return 100.0;
  }
  return value;
}

}  // namespace

Max17048BatterySensor::Max17048BatterySensor(
    int sdaPin,
    int sclPin,
    int alternateSdaPin,
    int alternateSclPin,
    bool logReadings
)
    : sdaPin_(sdaPin),
      sclPin_(sclPin),
      alternateSdaPin_(alternateSdaPin),
      alternateSclPin_(alternateSclPin),
      available_(false),
      logReadings_(logReadings) {}

const char* Max17048BatterySensor::name() const {
  return "max17048_battery";
}

bool Max17048BatterySensor::begin() {
  if (tryBeginBus(sdaPin_, sclPin_)) {
    available_ = true;
    return true;
  }
  if (tryBeginBus(alternateSdaPin_, alternateSclPin_)) {
    sdaPin_ = alternateSdaPin_;
    sclPin_ = alternateSclPin_;
    available_ = true;
    return true;
  }

  if (sdaPin_ < 0 || sclPin_ < 0) {
    Serial.println("Battery: MAX17048 I2C pins are not configured");
  } else {
    Serial.println("Battery: MAX17048 not detected");
  }
  available_ = false;
  return true;
}

bool Max17048BatterySensor::tryBeginBus(int sdaPin, int sclPin) {
  if (sdaPin < 0 || sclPin < 0) {
    return false;
  }
  Wire.begin(sdaPin, sclPin);
  std::uint16_t ignored = 0;
  if (!readRegister(SOC_REGISTER, ignored)) {
    return false;
  }

  Serial.print("Battery: MAX17048 detected on SDA=");
  Serial.print(sdaPin);
  Serial.print(" SCL=");
  Serial.println(sclPin);
  return true;
}

SensorResult Max17048BatterySensor::read() {
  ReadingSet readings;
  if (!available_) {
    return SensorResult::success(readings);
  }

  std::uint16_t rawVoltage = 0;
  std::uint16_t rawSoc = 0;
  if (!readRegister(VCELL_REGISTER, rawVoltage) || !readRegister(SOC_REGISTER, rawSoc)) {
    Serial.println("Battery: MAX17048 read failed");
    return SensorResult::success(readings);
  }

  const double voltage = static_cast<double>(rawVoltage) * VCELL_LSB_VOLTS;
  const double percent = clampPercent(static_cast<double>(rawSoc) * SOC_LSB_PERCENT);
  readings.batteryPct = percent;
  readings.batteryVoltageV = voltage;

  if (logReadings_) {
    Serial.print("Battery: voltage=");
    Serial.print(voltage, 3);
    Serial.print("V charge=");
    Serial.print(percent, 1);
    Serial.print("% raw_vcell=0x");
    printHex16(rawVoltage);
    Serial.print(" raw_soc=0x");
    printHex16(rawSoc);
    Serial.println();
  }
  return SensorResult::success(readings);
}

bool Max17048BatterySensor::readRegister(std::uint8_t registerAddress, std::uint16_t& value) const {
  Wire.beginTransmission(MAX17048_I2C_ADDRESS);
  Wire.write(registerAddress);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  if (Wire.requestFrom(MAX17048_I2C_ADDRESS, static_cast<std::uint8_t>(2)) != 2) {
    return false;
  }
  const std::uint8_t msb = Wire.read();
  const std::uint8_t lsb = Wire.read();
  value = static_cast<std::uint16_t>((static_cast<std::uint16_t>(msb) << 8) | lsb);
  return true;
}

}  // namespace bee_thing

#endif
