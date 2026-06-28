#pragma once

#include <string>
#include <utility>

#include "bee_thing/core/Config.h"

namespace bee_thing {

// Result of loading runtime config from persistent storage.
//
// A missing config is not an error: it is the expected first-boot state and
// should send the firmware into config mode with build defaults.
struct ConfigLoadResult {
  // False means storage itself failed, for example NVS could not be opened.
  bool ok;

  // True only when a persisted config record was found.
  bool found;

  // The effective config to keep using after the load attempt. For missing or
  // failed loads this is the caller-provided defaults.
  FirmwareConfig config;

  // Storage-level error. Empty for successful loads, including missing config.
  std::string error;

  [[nodiscard]] static ConfigLoadResult loaded(FirmwareConfig config);
  [[nodiscard]] static ConfigLoadResult missing(FirmwareConfig defaults);
  [[nodiscard]] static ConfigLoadResult failed(FirmwareConfig defaults, std::string error);
};

class RuntimeConfigStore {
 public:
  virtual ~RuntimeConfigStore() = default;

  // Load runtime values over the provided defaults. Implementations should keep
  // build identity fields such as firmware version and hardware profile from
  // defaults, because those belong to the flashed binary.
  [[nodiscard]] virtual ConfigLoadResult load(const FirmwareConfig& defaults) = 0;

  // Persist the runtime-configurable fields. Callers own validation so stores can
  // stay simple and focused on IO.
  [[nodiscard]] virtual bool save(const FirmwareConfig& config) = 0;

  // Remove persisted config and return the device to first-boot behavior.
  [[nodiscard]] virtual bool clear() = 0;

  // Last storage-level error, intended for CLI and serial diagnostics.
  [[nodiscard]] virtual std::string lastError() const = 0;
};

// Test double used by native tests and future host-side simulations.
class MemoryRuntimeConfigStore final : public RuntimeConfigStore {
 public:
  [[nodiscard]] ConfigLoadResult load(const FirmwareConfig& defaults) override;
  [[nodiscard]] bool save(const FirmwareConfig& config) override;
  [[nodiscard]] bool clear() override;
  [[nodiscard]] std::string lastError() const override;

 private:
  // Separates "a config exists" from "the stored config happens to equal
  // defaults". This mirrors NVS, where an absent namespace key is meaningful.
  bool hasConfig_ = false;
  FirmwareConfig config_;
  std::string lastError_;
};

}  // namespace bee_thing
