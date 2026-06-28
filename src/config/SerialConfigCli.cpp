#include "config/SerialConfigCli.h"

#include <cstdint>

namespace bee_thing {

namespace {

constexpr std::uint32_t COMMAND_FLASH_MS = 80;

}  // namespace

SerialConfigCli::SerialConfigCli(Stream& stream, ConfigCli& cli, StatusIndicator& indicator)
    : stream_(stream), cli_(cli), indicator_(indicator) {}

SerialConfigCliResult SerialConfigCli::run() {
  beginSession();
  while (true) {
    const SerialConfigCliResult result = poll();
    if (result.shouldRun || result.shouldReboot) {
      return result;
    }
    delay(10);
  }
}

void SerialConfigCli::beginSession() {
  line_.clear();
  indicator_.set(StatusIndicatorState::Config);
  stream_.println();
  stream_.println("Bee Thing config mode");
  stream_.println("Type 'help' for commands.");
  printPrompt();
}

SerialConfigCliResult SerialConfigCli::poll() {
  // Accumulate serial input until a full command line is submitted.
  while (stream_.available() > 0) {
    const char character = static_cast<char>(stream_.read());
    if (character == '\n' || character == '\r') {
      if (line_.empty()) {
        printPrompt();
        continue;
      }

      // Execute the command and give visible feedback on success or error.
      indicator_.set(StatusIndicatorState::Command);
      const ConfigCommandResult result = cli_.execute(line_);
      delay(COMMAND_FLASH_MS);
      indicator_.set(result.ok ? StatusIndicatorState::Config : StatusIndicatorState::Error);

      if (!result.response.empty()) {
        stream_.println(result.response.c_str());
      }
      line_.clear();

      // Some commands intentionally leave config mode.
      if (result.shouldRun || result.shouldReboot) {
        return SerialConfigCliResult{result.shouldRun, result.shouldReboot};
      }
      printPrompt();
    } else if (character == '\b' || character == 127) {
      if (!line_.empty()) {
        line_.pop_back();
      }
    } else {
      line_.push_back(character);
    }
  }
  return SerialConfigCliResult{false, false};
}

void SerialConfigCli::printPrompt() {
  stream_.print("bee> ");
}

}  // namespace bee_thing
