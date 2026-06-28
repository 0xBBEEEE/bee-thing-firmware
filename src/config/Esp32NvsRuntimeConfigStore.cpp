#include "config/Esp32NvsRuntimeConfigStore.h"

#include <Arduino.h>

namespace bee_thing {

namespace {

constexpr const char* NVS_NAMESPACE = "bee-config";
constexpr const char* KEY_SCHEMA_VERSION = "schema";
constexpr const char* KEY_INGRESS_URL = "ingress";
constexpr const char* KEY_SCALE_TOKEN = "token";
constexpr const char* KEY_WIFI_SSID = "ssid";
constexpr const char* KEY_WIFI_PASSWORD = "wifi_pass";
constexpr const char* KEY_CELLULAR_APN = "cell_apn";
constexpr const char* KEY_CELLULAR_USERNAME = "cell_user";
constexpr const char* KEY_CELLULAR_PASSWORD = "cell_pass";
constexpr const char* KEY_CELLULAR_SIM_PIN = "cell_pin";
constexpr const char* KEY_HX711_SCALE_FACTOR = "hx_scale";
constexpr const char* KEY_HX711_TARE_OFFSET = "hx_tare";
constexpr const char* KEY_SLEEP_SECONDS = "sleep";

bool putStringAllowEmpty(Preferences& preferences, const char* key, const std::string& value) {
  return preferences.putString(key, value.c_str()) > 0 || value.empty();
}

}  // namespace

Esp32NvsRuntimeConfigStore::Esp32NvsRuntimeConfigStore() : preferences_(), lastError_() {}

ConfigLoadResult Esp32NvsRuntimeConfigStore::load(const FirmwareConfig& defaults) {
  // Preferences cannot open a missing namespace in read-only mode. Opening it
  // writable lets first boot be reported as missing config instead of IO error.
  lastError_.clear();
  if (!preferences_.begin(NVS_NAMESPACE, false)) {
    lastError_ = "failed to open NVS config namespace";
    return ConfigLoadResult::failed(defaults, lastError_);
  }

  if (!preferences_.isKey(KEY_SCHEMA_VERSION)) {
    preferences_.end();
    return ConfigLoadResult::missing(defaults);
  }

  // Start from build defaults, then overlay runtime-owned fields from NVS.
  FirmwareConfig config = defaults;
  config.schemaVersion = preferences_.getUShort(KEY_SCHEMA_VERSION, FIRMWARE_CONFIG_SCHEMA_VERSION);
  config.ingressUrl = preferences_.getString(KEY_INGRESS_URL, defaults.ingressUrl.c_str()).c_str();
  config.scaleToken = preferences_.getString(KEY_SCALE_TOKEN, defaults.scaleToken.c_str()).c_str();
  config.wifiSsid = preferences_.getString(KEY_WIFI_SSID, defaults.wifiSsid.c_str()).c_str();
  config.wifiPassword = preferences_.getString(KEY_WIFI_PASSWORD, defaults.wifiPassword.c_str()).c_str();
  config.cellularApn = preferences_.getString(KEY_CELLULAR_APN, defaults.cellularApn.c_str()).c_str();
  config.cellularUsername =
      preferences_.getString(KEY_CELLULAR_USERNAME, defaults.cellularUsername.c_str()).c_str();
  config.cellularPassword =
      preferences_.getString(KEY_CELLULAR_PASSWORD, defaults.cellularPassword.c_str()).c_str();
  config.cellularSimPin = preferences_.getString(KEY_CELLULAR_SIM_PIN, defaults.cellularSimPin.c_str()).c_str();
  config.hx711ScaleFactor = preferences_.getDouble(KEY_HX711_SCALE_FACTOR, defaults.hx711ScaleFactor);
  config.hx711TareOffset = preferences_.getDouble(KEY_HX711_TARE_OFFSET, defaults.hx711TareOffset);
  config.measurementIntervalSeconds = preferences_.getUInt(KEY_SLEEP_SECONDS, defaults.measurementIntervalSeconds);

  preferences_.end();
  return ConfigLoadResult::loaded(config);
}

bool Esp32NvsRuntimeConfigStore::save(const FirmwareConfig& config) {
  // Write every runtime field and keep going long enough to close Preferences.
  lastError_.clear();
  if (!preferences_.begin(NVS_NAMESPACE, false)) {
    lastError_ = "failed to open NVS config namespace";
    return false;
  }

  bool ok = true;
  ok = preferences_.putUShort(KEY_SCHEMA_VERSION, config.schemaVersion) > 0 && ok;
  ok = putStringAllowEmpty(preferences_, KEY_INGRESS_URL, config.ingressUrl) && ok;
  ok = putStringAllowEmpty(preferences_, KEY_SCALE_TOKEN, config.scaleToken) && ok;
  ok = putStringAllowEmpty(preferences_, KEY_WIFI_SSID, config.wifiSsid) && ok;
  ok = putStringAllowEmpty(preferences_, KEY_WIFI_PASSWORD, config.wifiPassword) && ok;
  ok = putStringAllowEmpty(preferences_, KEY_CELLULAR_APN, config.cellularApn) && ok;
  ok = putStringAllowEmpty(preferences_, KEY_CELLULAR_USERNAME, config.cellularUsername) && ok;
  ok = putStringAllowEmpty(preferences_, KEY_CELLULAR_PASSWORD, config.cellularPassword) && ok;
  ok = putStringAllowEmpty(preferences_, KEY_CELLULAR_SIM_PIN, config.cellularSimPin) && ok;
  ok = preferences_.putDouble(KEY_HX711_SCALE_FACTOR, config.hx711ScaleFactor) > 0 && ok;
  ok = preferences_.putDouble(KEY_HX711_TARE_OFFSET, config.hx711TareOffset) > 0 && ok;
  ok = preferences_.putUInt(KEY_SLEEP_SECONDS, config.measurementIntervalSeconds) > 0 && ok;
  preferences_.end();

  if (!ok) {
    lastError_ = "failed to save config to NVS";
  }
  return ok;
}

bool Esp32NvsRuntimeConfigStore::clear() {
  // Clearing the namespace makes the next boot behave like first provisioning.
  lastError_.clear();
  if (!preferences_.begin(NVS_NAMESPACE, false)) {
    lastError_ = "failed to open NVS config namespace";
    return false;
  }
  const bool ok = preferences_.clear();
  preferences_.end();
  if (!ok) {
    lastError_ = "failed to clear NVS config namespace";
  }
  return ok;
}

std::string Esp32NvsRuntimeConfigStore::lastError() const {
  return lastError_;
}

}  // namespace bee_thing
