#include "bee_thing/core/Config.h"

#include <cmath>
#include <utility>

namespace bee_thing {

namespace {

constexpr std::size_t MAX_INGRESS_URL_LENGTH = 256;
constexpr std::size_t MAX_SCALE_TOKEN_LENGTH = 160;
constexpr std::size_t MAX_WIFI_SSID_LENGTH = 64;
constexpr std::size_t MAX_WIFI_PASSWORD_LENGTH = 128;
constexpr std::size_t MAX_CELLULAR_APN_LENGTH = 96;
constexpr std::size_t MAX_CELLULAR_CREDENTIAL_LENGTH = 96;
constexpr std::size_t MAX_CELLULAR_SIM_PIN_LENGTH = 16;
constexpr std::uint32_t MIN_MEASUREMENT_INTERVAL_SECONDS = 10;
constexpr std::uint32_t MAX_MEASUREMENT_INTERVAL_SECONDS = 86400;

[[nodiscard]] bool isBlank(const std::string& value) {
  return value.empty();
}

}  // namespace

FirmwareConfigValidationResult FirmwareConfigValidationResult::valid() {
  return FirmwareConfigValidationResult{true, ""};
}

FirmwareConfigValidationResult FirmwareConfigValidationResult::invalid(std::string error) {
  return FirmwareConfigValidationResult{false, std::move(error)};
}

FirmwareConfigValidationResult validateFirmwareConfig(const FirmwareConfig& config) {
  // Check format compatibility before trusting persisted fields.
  if (config.schemaVersion != FIRMWARE_CONFIG_SCHEMA_VERSION) {
    return FirmwareConfigValidationResult::invalid("unsupported config schema version");
  }

  // Check required network identity and destination values.
  if (isBlank(config.ingressUrl)) {
    return FirmwareConfigValidationResult::invalid("ingress.url is required");
  }
  if (config.ingressUrl.size() > MAX_INGRESS_URL_LENGTH) {
    return FirmwareConfigValidationResult::invalid("ingress.url is too long");
  }
  if (isBlank(config.scaleToken)) {
    return FirmwareConfigValidationResult::invalid("scale.token is required");
  }
  if (config.scaleToken.size() > MAX_SCALE_TOKEN_LENGTH) {
    return FirmwareConfigValidationResult::invalid("scale.token is too long");
  }
#if defined(BEE_TRANSPORT_CELLULAR_HTTP)
  if (config.cellularApn.size() > MAX_CELLULAR_APN_LENGTH) {
    return FirmwareConfigValidationResult::invalid("cellular.apn is too long");
  }
  if (config.cellularUsername.size() > MAX_CELLULAR_CREDENTIAL_LENGTH) {
    return FirmwareConfigValidationResult::invalid("cellular.username is too long");
  }
  if (config.cellularPassword.size() > MAX_CELLULAR_CREDENTIAL_LENGTH) {
    return FirmwareConfigValidationResult::invalid("cellular.password is too long");
  }
  if (config.cellularSimPin.size() > MAX_CELLULAR_SIM_PIN_LENGTH) {
    return FirmwareConfigValidationResult::invalid("cellular.sim_pin is too long");
  }
#else
  if (isBlank(config.wifiSsid)) {
    return FirmwareConfigValidationResult::invalid("wifi.ssid is required");
  }
  if (config.wifiSsid.size() > MAX_WIFI_SSID_LENGTH) {
    return FirmwareConfigValidationResult::invalid("wifi.ssid is too long");
  }
  if (config.wifiPassword.size() > MAX_WIFI_PASSWORD_LENGTH) {
    return FirmwareConfigValidationResult::invalid("wifi.password is too long");
  }
#endif

  // Check calibration values used directly by the sensor conversion.
  if (!std::isfinite(config.hx711ScaleFactor) || config.hx711ScaleFactor == 0.0) {
    return FirmwareConfigValidationResult::invalid("hx711.scale_factor must be a non-zero finite number");
  }
  if (!std::isfinite(config.hx711TareOffset)) {
    return FirmwareConfigValidationResult::invalid("hx711.tare_offset must be finite");
  }

  // Check sleep interval bounds to avoid tight boot loops or impractical sleeps.
  if (config.measurementIntervalSeconds < MIN_MEASUREMENT_INTERVAL_SECONDS ||
      config.measurementIntervalSeconds > MAX_MEASUREMENT_INTERVAL_SECONDS) {
    return FirmwareConfigValidationResult::invalid("sleep.seconds must be between 10 and 86400");
  }
  return FirmwareConfigValidationResult::valid();
}

}  // namespace bee_thing
