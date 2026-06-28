#pragma once

#include <Preferences.h>

#include <cstdint>
#include <string>

namespace bee_thing {

// Result of reserving the next persistent boot counter.
struct Esp32BootCounterResult {
  // False means NVS could not be opened or updated.
  bool ok;

  // Counter value reserved for the current boot. The caller may still use it as
  // a best-effort value when ok is false, but it is not persisted in that case.
  std::uint32_t bootCount;

  // User-facing failure reason. Empty on success.
  std::string error;
};

// ESP32 NVS-backed monotonic boot counter.
//
// The firmware deep-sleeps between measurements, which restarts normal RAM.
// Persisting this counter keeps message IDs unique across wake cycles and
// manual resets without tying it to user-editable runtime configuration.
class Esp32NvsBootCounter final {
 public:
  Esp32NvsBootCounter();

  // Increment and persist the counter, returning the value reserved for this
  // boot. The counter starts at 1 so the all-zero ID component remains a clear
  // sign that persistence failed or old firmware generated the message.
  [[nodiscard]] Esp32BootCounterResult next();

 private:
  // Arduino Preferences object bound only while next() is running.
  Preferences preferences_;
};

}  // namespace bee_thing
