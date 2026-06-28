#include "bee_thing/core/ConfigCli.h"

#include <cerrno>
#include <cstdlib>
#include <limits>
#include <sstream>
#include <utility>
#include <vector>

namespace bee_thing {

namespace {

// Serial terminals may submit CR, LF, or CRLF. The command parser expects the
// command content only.
[[nodiscard]] std::string trimLineEnding(std::string value) {
  while (!value.empty() && (value.back() == '\r' || value.back() == '\n')) {
    value.pop_back();
  }
  return value;
}

// Split one command line into tokens while preserving spaces inside simple
// single- or double-quoted values. This is intentionally small, not a general
// shell parser.
[[nodiscard]] bool tokenize(const std::string& line, std::vector<std::string>& tokens, std::string& error) {
  bool inQuote = false;
  bool hasToken = false;
  char quote = '\0';
  std::string current;

  for (const char character : line) {
    if (inQuote) {
      if (character == quote) {
        inQuote = false;
      } else {
        current.push_back(character);
      }
      hasToken = true;
      continue;
    }

    if (character == '"' || character == '\'') {
      inQuote = true;
      quote = character;
      hasToken = true;
      continue;
    }

    if (character == ' ' || character == '\t') {
      if (hasToken) {
        tokens.push_back(current);
        current.clear();
        hasToken = false;
      }
      continue;
    }

    current.push_back(character);
    hasToken = true;
  }

  if (inQuote) {
    error = "unterminated quoted value";
    return false;
  }

  if (hasToken) {
    tokens.push_back(current);
  }

  return true;
}

// Rejoin value tokens so unquoted values containing spaces still work after the
// command name and key have been parsed.
[[nodiscard]] std::string joinValue(const std::vector<std::string>& tokens, std::size_t firstIndex) {
  std::string value;
  for (std::size_t index = firstIndex; index < tokens.size(); ++index) {
    if (index > firstIndex) {
      value.push_back(' ');
    }
    value += tokens[index];
  }
  return value;
}

[[nodiscard]] std::string joinModuleNames(const std::vector<std::string>& modules) {
  if (modules.empty()) {
    return "none";
  }

  std::string value;
  for (std::size_t index = 0; index < modules.size(); ++index) {
    if (index > 0) {
      value += ",";
    }
    value += modules[index];
  }
  return value;
}

[[nodiscard]] std::string compiledSensors() {
  std::vector<std::string> sensors;
#if defined(BEE_SENSOR_HX711)
  sensors.emplace_back("hx711");
#endif
#if defined(BEE_SENSOR_FIXED_WEIGHT)
  sensors.emplace_back("fixed_weight");
#endif
#if defined(BEE_SENSOR_MAX17048_BATTERY)
  sensors.emplace_back("max17048_battery");
#endif
  return joinModuleNames(sensors);
}

[[nodiscard]] std::string compiledTransports() {
  std::vector<std::string> transports;
#if defined(BEE_TRANSPORT_WIFI_HTTP)
  transports.emplace_back("wifi_http");
#endif
#if defined(BEE_TRANSPORT_CELLULAR_HTTP)
  transports.emplace_back("cellular_http");
#endif
  return joinModuleNames(transports);
}

// Show enough of a secret to let a user recognize it without leaking the full
// credential over serial logs.
[[nodiscard]] std::string maskSecret(const std::string& value) {
  constexpr std::size_t visibleEdgeChars = 3;
  if (value.empty()) {
    return "";
  }
  if (value.size() <= visibleEdgeChars * 2) {
    return "********";
  }
  return value.substr(0, visibleEdgeChars) + "..." + value.substr(value.size() - visibleEdgeChars);
}

// Keep numeric output compact for human CLI responses.
[[nodiscard]] std::string toString(double value) {
  std::ostringstream stream;
  stream << value;
  return stream.str();
}

// Render the complete config in the same key namespace accepted by set/get.
[[nodiscard]] std::string showConfig(
    const FirmwareConfig& config,
    const std::string& configModeReason,
    const std::string& diagnostics
) {
  std::ostringstream stream;
  stream << "config.mode.reason=" << configModeReason << '\n';
  stream << "schema.version=" << config.schemaVersion << '\n';
  stream << "firmware.version=" << config.firmwareVersion << '\n';
  stream << "hardware.profile=" << config.hardwareProfile << '\n';
  stream << "build.sensors=" << compiledSensors() << '\n';
  stream << "build.transports=" << compiledTransports() << '\n';
  stream << "ingress.url=" << config.ingressUrl << '\n';
  stream << "scale.token=" << maskSecret(config.scaleToken) << '\n';
  stream << "wifi.ssid=" << config.wifiSsid << '\n';
  stream << "wifi.password=" << maskSecret(config.wifiPassword) << '\n';
  stream << "cellular.apn=" << config.cellularApn << '\n';
  stream << "cellular.username=" << config.cellularUsername << '\n';
  stream << "cellular.password=" << maskSecret(config.cellularPassword) << '\n';
  stream << "cellular.sim_pin=" << maskSecret(config.cellularSimPin) << '\n';
  stream << "hx711.scale_factor=" << toString(config.hx711ScaleFactor) << '\n';
  stream << "hx711.tare_offset=" << toString(config.hx711TareOffset) << '\n';
  stream << "sleep.seconds=" << config.measurementIntervalSeconds;
  if (!diagnostics.empty()) {
    stream << '\n' << diagnostics;
  }
  return stream.str();
}

// Return one display-safe config value. Secrets are masked even when requested
// directly through get.
[[nodiscard]] std::string getConfigValue(const FirmwareConfig& config, const std::string& key, bool& known) {
  known = true;
  if (key == "schema.version") {
    return std::to_string(config.schemaVersion);
  }
  if (key == "firmware.version") {
    return config.firmwareVersion;
  }
  if (key == "hardware.profile") {
    return config.hardwareProfile;
  }
  if (key == "build.sensors") {
    return compiledSensors();
  }
  if (key == "build.transports") {
    return compiledTransports();
  }
  if (key == "ingress.url") {
    return config.ingressUrl;
  }
  if (key == "scale.token") {
    return maskSecret(config.scaleToken);
  }
  if (key == "wifi.ssid") {
    return config.wifiSsid;
  }
  if (key == "wifi.password") {
    return maskSecret(config.wifiPassword);
  }
  if (key == "cellular.apn") {
    return config.cellularApn;
  }
  if (key == "cellular.username") {
    return config.cellularUsername;
  }
  if (key == "cellular.password") {
    return maskSecret(config.cellularPassword);
  }
  if (key == "cellular.sim_pin") {
    return maskSecret(config.cellularSimPin);
  }
  if (key == "hx711.scale_factor") {
    return toString(config.hx711ScaleFactor);
  }
  if (key == "hx711.tare_offset") {
    return toString(config.hx711TareOffset);
  }
  if (key == "sleep.seconds") {
    return std::to_string(config.measurementIntervalSeconds);
  }
  known = false;
  return "";
}

// Parse floating-point fields with full-string validation so "12abc" is not
// accepted as "12".
[[nodiscard]] bool parseDouble(const std::string& value, double& parsed) {
  errno = 0;
  char* end = nullptr;
  const double result = std::strtod(value.c_str(), &end);
  if (errno != 0 || end == value.c_str() || *end != '\0') {
    return false;
  }
  parsed = result;
  return true;
}

// Parse unsigned interval values without accepting overflow or trailing text.
[[nodiscard]] bool parseUInt32(const std::string& value, std::uint32_t& parsed) {
  errno = 0;
  char* end = nullptr;
  const unsigned long result = std::strtoul(value.c_str(), &end, 10);
  if (errno != 0 || end == value.c_str() || *end != '\0' ||
      result > std::numeric_limits<std::uint32_t>::max()) {
    return false;
  }
  parsed = static_cast<std::uint32_t>(result);
  return true;
}

// Apply one CLI key/value pair to the working config. Validation of cross-field
// correctness happens later in validate/save/run.
[[nodiscard]] bool setConfigValue(
    FirmwareConfig& config,
    const std::string& key,
    const std::string& value,
    std::string& error
) {
  if (key == "ingress.url") {
    config.ingressUrl = value;
    return true;
  }
  if (key == "scale.token") {
    config.scaleToken = value;
    return true;
  }
  if (key == "wifi.ssid") {
    config.wifiSsid = value;
    return true;
  }
  if (key == "wifi.password") {
    config.wifiPassword = value;
    return true;
  }
  if (key == "cellular.apn") {
    config.cellularApn = value;
    return true;
  }
  if (key == "cellular.username") {
    config.cellularUsername = value;
    return true;
  }
  if (key == "cellular.password") {
    config.cellularPassword = value;
    return true;
  }
  if (key == "cellular.sim_pin") {
    config.cellularSimPin = value;
    return true;
  }
  if (key == "hx711.scale_factor") {
    double parsed = 0.0;
    if (!parseDouble(value, parsed)) {
      error = "hx711.scale_factor expects a number";
      return false;
    }
    config.hx711ScaleFactor = parsed;
    return true;
  }
  if (key == "hx711.tare_offset") {
    double parsed = 0.0;
    if (!parseDouble(value, parsed)) {
      error = "hx711.tare_offset expects a number";
      return false;
    }
    config.hx711TareOffset = parsed;
    return true;
  }
  if (key == "sleep.seconds") {
    std::uint32_t parsed = 0;
    if (!parseUInt32(value, parsed)) {
      error = "sleep.seconds expects a positive integer";
      return false;
    }
    config.measurementIntervalSeconds = parsed;
    return true;
  }

  error = "unknown config key";
  return false;
}

[[nodiscard]] std::string helpText() {
  return "commands: help, show, get <key>, set <key> <value>, validate, save, factory-reset, run, reboot";
}

}  // namespace

ConfigCommandResult ConfigCommandResult::success(std::string response) {
  return ConfigCommandResult{true, false, false, std::move(response)};
}

ConfigCommandResult ConfigCommandResult::failure(std::string response) {
  return ConfigCommandResult{false, false, false, std::move(response)};
}

ConfigCli::ConfigCli(
    RuntimeConfigStore& store,
    FirmwareConfig defaults,
    FirmwareConfig current,
    std::string configModeReason,
    std::function<std::string()> diagnosticsProvider
)
    : store_(store),
      defaults_(std::move(defaults)),
      config_(std::move(current)),
      configModeReason_(std::move(configModeReason)),
      diagnosticsProvider_(std::move(diagnosticsProvider)) {}

ConfigCommandResult ConfigCli::set(const std::string& key, const std::string& value) {
  std::string error;
  if (!setConfigValue(config_, key, value, error)) {
    return ConfigCommandResult::failure("ERR " + error);
  }
  return ConfigCommandResult::success("OK");
}

ConfigCommandResult ConfigCli::execute(const std::string& line) {
  // Parse the incoming line before dispatching to command handlers.
  std::vector<std::string> tokens;
  std::string error;
  if (!tokenize(trimLineEnding(line), tokens, error)) {
    return ConfigCommandResult::failure("ERR " + error);
  }
  if (tokens.empty()) {
    return ConfigCommandResult::success("");
  }

  const std::string& command = tokens[0];

  // Read-only commands expose help or display-safe config values.
  if (command == "help") {
    return ConfigCommandResult::success("OK " + helpText());
  }
  if (command == "show") {
    const std::string diagnostics = diagnosticsProvider_ ? diagnosticsProvider_() : "";
    return ConfigCommandResult::success("OK\n" + showConfig(config_, configModeReason_, diagnostics));
  }
  if (command == "get") {
    if (tokens.size() != 2) {
      return ConfigCommandResult::failure("ERR usage: get <key>");
    }
    if (tokens[1] == "config.mode.reason") {
      return ConfigCommandResult::success("OK config.mode.reason=" + configModeReason_);
    }
    bool known = false;
    const std::string value = getConfigValue(config_, tokens[1], known);
    if (!known) {
      return ConfigCommandResult::failure("ERR unknown config key");
    }
    return ConfigCommandResult::success("OK " + tokens[1] + "=" + value);
  }

  // Mutating commands update only the in-memory working copy.
  if (command == "set") {
    if (tokens.size() < 3) {
      return ConfigCommandResult::failure("ERR usage: set <key> <value>");
    }
    const std::string value = joinValue(tokens, 2);
    return set(tokens[1], value);
  }

  // Validation and save are explicit so users can inspect errors before writing
  // to persistent storage.
  if (command == "validate") {
    const FirmwareConfigValidationResult result = validateFirmwareConfig(config_);
    if (!result.ok) {
      return ConfigCommandResult::failure("ERR " + result.error);
    }
    return ConfigCommandResult::success("OK");
  }
  if (command == "save") {
    const FirmwareConfigValidationResult result = validateFirmwareConfig(config_);
    if (!result.ok) {
      return ConfigCommandResult::failure("ERR " + result.error);
    }
    if (!store_.save(config_)) {
      return ConfigCommandResult::failure("ERR " + store_.lastError());
    }
    return ConfigCommandResult::success("OK saved");
  }

  // Factory reset clears persistence and returns the session to build defaults.
  if (command == "factory-reset") {
    if (!store_.clear()) {
      return ConfigCommandResult::failure("ERR " + store_.lastError());
    }
    config_ = defaults_;
    return ConfigCommandResult::success("OK factory defaults restored");
  }

  // Session-control commands tell the outer shell what to do next.
  if (command == "run") {
    const FirmwareConfigValidationResult result = validateFirmwareConfig(config_);
    if (!result.ok) {
      return ConfigCommandResult::failure("ERR " + result.error);
    }
    ConfigCommandResult resultCommand = ConfigCommandResult::success("OK running measurement cycle");
    resultCommand.shouldRun = true;
    return resultCommand;
  }
  if (command == "reboot") {
    ConfigCommandResult result = ConfigCommandResult::success("OK rebooting");
    result.shouldReboot = true;
    return result;
  }

  return ConfigCommandResult::failure("ERR unknown command");
}

const FirmwareConfig& ConfigCli::config() const {
  return config_;
}

}  // namespace bee_thing
