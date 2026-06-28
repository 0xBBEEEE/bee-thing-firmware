#pragma once

#include <cstdint>
#include <string>

namespace bee_thing {

// Increment this when the persisted runtime configuration changes in a way that
// older firmware cannot safely interpret.
constexpr std::uint16_t FIRMWARE_CONFIG_SCHEMA_VERSION = 1;

// Complete configuration used by one measurement cycle.
//
// The firmware starts from compile-time defaults, then overlays values loaded
// from runtime storage. Build identity fields stay compile-time owned, while
// deployment fields such as WiFi credentials and scale token should normally be
// provisioned after flashing.
struct FirmwareConfig {
  // Human-readable firmware build version included in outgoing measurements.
  std::string firmwareVersion;

  // Board/profile identifier included in measurements and message IDs. This is
  // not the physical scale identity; the scale token fills that role.
  std::string hardwareProfile;

  // HTTP endpoint that receives the encoded Bee Thing measurement payload.
  std::string ingressUrl;

  // Secret bearer token identifying the physical scale at the ingress API.
  std::string scaleToken;

  // WiFi station credentials used by the HTTP transport.
  std::string wifiSsid;
  std::string wifiPassword;

  // Cellular packet-data settings used by the 4G HTTP transport.
  std::string cellularApn;
  std::string cellularUsername;
  std::string cellularPassword;
  std::string cellularSimPin;

  // Linear HX711 calibration: calibrated units = (raw - tare) / scale factor.
  double hx711ScaleFactor = 1.0;
  double hx711TareOffset = 0.0;

  // Deep sleep duration between measurement cycles.
  std::uint32_t measurementIntervalSeconds = 900;

  // Version of the persisted runtime config format, not the firmware version.
  std::uint16_t schemaVersion = FIRMWARE_CONFIG_SCHEMA_VERSION;
};

struct FirmwareConfigValidationResult {
  // True when the config is safe enough to run a measurement cycle.
  bool ok;

  // First validation error. Empty when ok is true.
  std::string error;

  [[nodiscard]] static FirmwareConfigValidationResult valid();
  [[nodiscard]] static FirmwareConfigValidationResult invalid(std::string error);
};

// Validate only the values needed to run safely. This intentionally treats blank
// runtime secrets as invalid so first boot falls into config mode instead of
// attempting a doomed network cycle.
[[nodiscard]] FirmwareConfigValidationResult validateFirmwareConfig(const FirmwareConfig& config);

}  // namespace bee_thing
