#include "bee_thing/core/ConfigStore.h"

#include <utility>

namespace bee_thing {

ConfigLoadResult ConfigLoadResult::loaded(FirmwareConfig config) {
  return ConfigLoadResult{true, true, std::move(config), ""};
}

ConfigLoadResult ConfigLoadResult::missing(FirmwareConfig defaults) {
  return ConfigLoadResult{true, false, std::move(defaults), ""};
}

ConfigLoadResult ConfigLoadResult::failed(FirmwareConfig defaults, std::string error) {
  return ConfigLoadResult{false, false, std::move(defaults), std::move(error)};
}

ConfigLoadResult MemoryRuntimeConfigStore::load(const FirmwareConfig& defaults) {
  lastError_.clear();
  if (!hasConfig_) {
    return ConfigLoadResult::missing(defaults);
  }

  FirmwareConfig loaded = config_;
  loaded.firmwareVersion = defaults.firmwareVersion;
  loaded.hardwareProfile = defaults.hardwareProfile;
  return ConfigLoadResult::loaded(loaded);
}

bool MemoryRuntimeConfigStore::save(const FirmwareConfig& config) {
  config_ = config;
  hasConfig_ = true;
  lastError_.clear();
  return true;
}

bool MemoryRuntimeConfigStore::clear() {
  hasConfig_ = false;
  lastError_.clear();
  return true;
}

std::string MemoryRuntimeConfigStore::lastError() const {
  return lastError_;
}

}  // namespace bee_thing
