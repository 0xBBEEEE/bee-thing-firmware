#pragma once

#include <Preferences.h>

#include "bee_thing/core/ConfigStore.h"

namespace bee_thing {

// ESP32 NVS-backed runtime config store.
//
// Preferences is kept in the adapter instead of the core so native tests and
// non-ESP32 ports can use the same RuntimeConfigStore interface.
class Esp32NvsRuntimeConfigStore final : public RuntimeConfigStore {
 public:
  Esp32NvsRuntimeConfigStore();

  [[nodiscard]] ConfigLoadResult load(const FirmwareConfig& defaults) override;
  [[nodiscard]] bool save(const FirmwareConfig& config) override;
  [[nodiscard]] bool clear() override;
  [[nodiscard]] std::string lastError() const override;

 private:
  // Arduino Preferences object bound to the Bee Thing config namespace during
  // each operation.
  Preferences preferences_;

  // Last NVS operation error, exposed to the serial CLI.
  std::string lastError_;
};

}  // namespace bee_thing
