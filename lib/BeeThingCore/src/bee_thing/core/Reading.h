#pragma once

#include <optional>
#include <string>

namespace bee_thing {

// Normalized sensor values collected during one wake cycle.
//
// Every field is optional because different hardware profiles may expose
// different sensors, and a sensor may fail independently from others.
struct ReadingSet {
  std::optional<double> weightKg;
  std::optional<double> temperatureC;
  std::optional<double> humidityPct;
  std::optional<double> batteryPct;
  std::optional<double> batteryVoltageV;

  // True when at least one field contains a measurement worth sending.
  [[nodiscard]] bool hasAnyMeasurement() const;

  // Overlay any present values from another set. This lets the app collect
  // readings from multiple sensors without each sensor needing to know the full
  // device schema.
  void mergeFrom(const ReadingSet& other);
};

// Metadata about the firmware and hardware that produced a measurement.
struct DeviceInfo {
  // Firmware build version, not the runtime config schema version.
  std::string firmware;

  // Hardware profile or board preset that built the firmware.
  std::string hardwareProfile;

  // Coarse transport family such as "wifi" or a future "lorawan".
  std::string networkType;
};

// Transport-neutral message passed from the core app to a transport.
//
// Protocol-specific transports decide how to encode this envelope.
struct MeasurementEnvelope {
  std::string schemaVersion;
  std::string messageId;
  DeviceInfo device;
  ReadingSet readings;
};

}  // namespace bee_thing
