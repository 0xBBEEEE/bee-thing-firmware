#pragma once

#include <Arduino.h>

#include "bee_thing/core/ConfigCli.h"
#include "bee_thing/core/ConfigMode.h"

namespace bee_thing {

// Exit signal from the blocking serial config loop.
struct SerialConfigCliResult {
  // Leave config mode and continue with the normal measurement cycle.
  bool shouldRun;

  // Reboot the board immediately after returning to setup().
  bool shouldReboot;
};

// Serial/USB shell for the hardware-independent ConfigCli.
//
// This class owns line buffering and prompt printing only. Command semantics
// live in ConfigCli so they can be tested without Arduino Stream.
class SerialConfigCli {
 public:
  SerialConfigCli(Stream& stream, ConfigCli& cli, StatusIndicator& indicator);

  // Block until the user asks to run or reboot. This is intentional: config mode
  // is an explicit awake state, entered by button, invalid config, or config-only
  // firmware.
  [[nodiscard]] SerialConfigCliResult run();

  // Start an interactive session without blocking, so other config transports
  // such as the WiFi portal can be polled in the same loop.
  void beginSession();

  // Process available serial input and return once no complete command remains.
  [[nodiscard]] SerialConfigCliResult poll();

 private:
  void printPrompt();

  std::string line_;

  // Borrowed Stream, usually Serial over UART or USB CDC.
  Stream& stream_;

  // Borrowed core command processor.
  ConfigCli& cli_;

  // Borrowed board indicator used for feedback after each command.
  StatusIndicator& indicator_;
};

}  // namespace bee_thing
