#pragma once

#include <cstdint>

#include "bee_thing/core/ConfigMode.h"

namespace bee_thing {

// Board-specific pins used by the config-mode UX.
//
// Use -1 for any optional pin that is not wired on a board preset. A board may
// expose either a discrete RGB LED or one WS2812-style onboard RGB LED.
struct Esp32ConfigHardwarePins {
  // User/config button. When configured, it is also used as deep-sleep wake
  // source so config mode does not need to be polled on every normal boot.
  int configButtonPin;

  // Discrete RGB LED pins. All three must be configured to enable this mode.
  int ledRedPin;
  int ledGreenPin;
  int ledBluePin;

  // Single addressable RGB LED pin, for example the Super Mini ESP32-S3 onboard
  // WS2812 on GPIO48.
  int ws2812LedPin;

  // True for the common pull-up button wiring where pressed reads LOW.
  bool buttonActiveLow;

  // Applies only to the three discrete RGB pins, not to WS2812 output.
  bool ledActiveHigh;
};

// ESP32 implementation of config trigger and status indication.
//
// Keeping this board logic behind the core interfaces lets native tests exercise
// config mode without Arduino, and lets new boards provide their own pin preset.
class Esp32ConfigHardware final : public ConfigModeTrigger, public StatusIndicator {
 public:
  explicit Esp32ConfigHardware(Esp32ConfigHardwarePins pins);

  // Configure GPIO directions and switch the LED off.
  void begin();

  // Register the config button as an ext0 deep-sleep wake source when present.
  void enableDeepSleepWakeup() const;

  // Read the config button's current pressed state.
  [[nodiscard]] bool isConfigRequested() const override;

  // Map a semantic status state to a low-brightness RGB color.
  void set(StatusIndicatorState state) override;

  // Animate the WiFi portal status. WS2812 boards get a soft cyan breathing
  // effect; boards with discrete RGB pins fall back to the same cyan color.
  void animateConfigPortal(std::uint32_t nowMs);

 private:
  // Write one semantic color to whichever LED style the board exposes.
  void writeStatusColor(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const;

  // True only when all three discrete RGB pins are configured.
  [[nodiscard]] bool hasRgbLed() const;

  // True when the board exposes an addressable one-pin RGB LED.
  [[nodiscard]] bool hasWs2812Led() const;

  Esp32ConfigHardwarePins pins_;
};

}  // namespace bee_thing
