#pragma once

#include <string>

#include "bee_thing/core/Reading.h"

namespace bee_thing {

// Encode the transport-neutral measurement envelope as Bee Thing HTTP JSON v1.
// This stays outside the core so LoRa, wired, or custom transports can use a
// different payload without changing sensor orchestration.
[[nodiscard]] std::string buildBeeThingJsonPayload(const MeasurementEnvelope& envelope);

}  // namespace bee_thing
