#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "bee_thing/core/Reading.h"
#include "bee_thing/core/Sensor.h"
#include "bee_thing/core/Transport.h"

namespace bee_thing {

// Result of one wake/read/send cycle.
struct FirmwareRunResult {
  // Mirrors transport success unless the app failed earlier while reading.
  bool ok;

  // User-facing failure reason. Empty on success.
  std::string error;

  // Transport result is included even on failed reads so callers can inspect
  // whether anything was attempted.
  TransportResult transport;
};

// Hardware-neutral orchestration loop.
//
// FirmwareApp reads all configured sensors, combines their normalized readings,
// wraps them in a measurement envelope, and delegates delivery to one transport.
class FirmwareApp {
 public:
  FirmwareApp(
      Sensor* const* sensors,
      std::size_t sensorCount,
      Transport& transport,
      DeviceInfo device,
      std::string messagePrefix,
      std::uint32_t bootCount
  );

  // Initialize transport first, then sensors. Returning false means the caller
  // should not attempt a measurement cycle.
  [[nodiscard]] bool begin();

  // Execute one read/send cycle. Deep sleep scheduling stays outside this class
  // so the core can be tested natively.
  [[nodiscard]] FirmwareRunResult runOnce();

 private:
  // Borrowed sensor instances owned by the board-specific wiring code.
  Sensor* const* sensors_;
  std::size_t sensorCount_;

  // Borrowed transport instance owned by the board-specific wiring code.
  Transport& transport_;
  DeviceInfo device_;

  // Prefix and counters used to create deterministic message IDs.
  std::string messagePrefix_;
  std::uint32_t bootCount_;
  std::uint32_t sequence_;
};

}  // namespace bee_thing
