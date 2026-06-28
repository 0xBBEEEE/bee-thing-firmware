#pragma once

#include <string>

#include "bee_thing/core/Reading.h"

namespace bee_thing {

// Result of delivering one measurement envelope.
struct TransportResult {
  bool ok;

  // Protocol status code when one exists, for example an HTTP response code.
  // Zero means the transport failed before receiving a protocol-level status.
  int statusCode;
  std::string error;

  [[nodiscard]] static TransportResult delivered(int statusCode);
  [[nodiscard]] static TransportResult failed(std::string error, int statusCode = 0);
};

class Transport {
 public:
  virtual ~Transport() = default;

  // Stable short name used for diagnostics and future module registries.
  [[nodiscard]] virtual const char* name() const = 0;

  // Initialize network or bus resources needed before sending.
  [[nodiscard]] virtual bool begin() = 0;

  // Encode and deliver one normalized measurement envelope.
  [[nodiscard]] virtual TransportResult send(const MeasurementEnvelope& envelope) = 0;
};

}  // namespace bee_thing
