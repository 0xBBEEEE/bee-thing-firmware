#pragma once

#include <functional>
#include <string>

#include "bee_thing/core/Config.h"
#include "bee_thing/core/ConfigStore.h"

namespace bee_thing {

// Outcome of a single config command.
//
// The command response is intentionally text-based so the same core parser can
// drive a human serial terminal and a host-side automation CLI.
struct ConfigCommandResult {
  // False means the command was understood enough to return a user-facing error.
  bool ok;

  // True when the config mode loop should exit and continue with one
  // measurement cycle.
  bool shouldRun;

  // True when the board should reboot after sending the response.
  bool shouldReboot;

  // Line-oriented response printed by the transport-specific shell.
  std::string response;

  [[nodiscard]] static ConfigCommandResult success(std::string response);
  [[nodiscard]] static ConfigCommandResult failure(std::string response);
};

// Hardware-independent command processor for runtime configuration.
//
// This class owns the editable in-memory config during a config-mode session.
// It does not know whether commands came from Serial, USB, BLE, or a future WiFi
// portal, which keeps the parser testable without ESP32 hardware.
class ConfigCli {
 public:
  // defaults are kept so factory-reset can restore build-time defaults without
  // needing to query the store again.
  ConfigCli(
      RuntimeConfigStore& store,
      FirmwareConfig defaults,
      FirmwareConfig current,
      std::string configModeReason = "unknown",
      std::function<std::string()> diagnosticsProvider = {}
  );

  // Parse and execute one complete command line. The line may include a trailing
  // CR/LF from serial input.
  [[nodiscard]] ConfigCommandResult execute(const std::string& line);

  // Apply one config value without going through shell tokenization. Structured
  // transports can use this when values contain spaces or quote characters.
  [[nodiscard]] ConfigCommandResult set(const std::string& key, const std::string& value);

  // Current in-memory config, including unsaved edits made by set commands.
  [[nodiscard]] const FirmwareConfig& config() const;

 private:
  // External persistence boundary. ConfigCli validates before save but delegates
  // the actual storage mechanism.
  RuntimeConfigStore& store_;

  // Build defaults used for factory-reset.
  FirmwareConfig defaults_;

  // Mutable working copy edited by commands before it is persisted.
  FirmwareConfig config_;

  // Why this config-mode session was opened, for operator diagnostics.
  std::string configModeReason_;

  // Optional hardware diagnostics appended to the show command.
  std::function<std::string()> diagnosticsProvider_;
};

}  // namespace bee_thing
