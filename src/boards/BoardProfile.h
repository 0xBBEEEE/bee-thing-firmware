#pragma once

#include "config/Esp32ConfigHardware.h"

namespace bee_thing {

// Compile-time board definition derived from the selected PlatformIO preset.
//
// It intentionally contains only physical board wiring. Sensors and transports
// are selected independently so a board can host several validated firmware
// profiles without duplicating pin definitions.
struct BoardProfile {
  Esp32ConfigHardwarePins configHardwarePins;
};

[[nodiscard]] BoardProfile buildBoardProfile();

}  // namespace bee_thing
