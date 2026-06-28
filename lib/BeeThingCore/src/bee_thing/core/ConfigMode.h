#pragma once

namespace bee_thing {

// Small semantic palette used by config-mode UX. Implementations can map these
// states to RGB colors, a single LED blink pattern, logs, or no output at all.
enum class StatusIndicatorState {
  Off,
  // Normal measurement cycle succeeded or is about to sleep.
  Normal,
  // Device is waiting for configuration commands.
  Config,
  // WiFi access point and HTTP config portal are active.
  ConfigPortal,
  // Config is missing or invalid, but the CLI can still be used to fix it.
  Warning,
  // Startup, sensor, transport, or command failure.
  Error,
  // Short acknowledgement that a command was received.
  Command,
};

// Abstract config request source. On ESP32 this is usually a button that can
// also wake the chip from deep sleep; tests can replace it with a simple fake.
class ConfigModeTrigger {
 public:
  virtual ~ConfigModeTrigger() = default;

  [[nodiscard]] virtual bool isConfigRequested() const = 0;
};

// Abstract status output. This prevents the core config flow from knowing
// whether a board has a WS2812, discrete RGB pins, or no indicator.
class StatusIndicator {
 public:
  virtual ~StatusIndicator() = default;

  virtual void set(StatusIndicatorState state) = 0;
};

// No-op trigger for tests or boards without a config button.
class NullConfigModeTrigger final : public ConfigModeTrigger {
 public:
  [[nodiscard]] bool isConfigRequested() const override {
    return false;
  }
};

// No-op indicator for tests or boards without a status LED.
class NullStatusIndicator final : public StatusIndicator {
 public:
  void set(StatusIndicatorState state) override {
    (void)state;
  }
};

}  // namespace bee_thing
