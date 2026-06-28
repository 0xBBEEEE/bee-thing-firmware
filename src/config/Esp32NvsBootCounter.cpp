#include "config/Esp32NvsBootCounter.h"

namespace bee_thing {

namespace {

constexpr const char* NVS_NAMESPACE = "bee-runtime";
constexpr const char* KEY_BOOT_COUNT = "boot_count";

}  // namespace

Esp32NvsBootCounter::Esp32NvsBootCounter() : preferences_() {}

Esp32BootCounterResult Esp32NvsBootCounter::next() {
  if (!preferences_.begin(NVS_NAMESPACE, false)) {
    return Esp32BootCounterResult{false, 0, "failed to open NVS runtime namespace"};
  }

  const std::uint32_t nextBootCount = preferences_.getUInt(KEY_BOOT_COUNT, 0) + 1;
  const bool saved = preferences_.putUInt(KEY_BOOT_COUNT, nextBootCount) > 0;
  preferences_.end();

  if (!saved) {
    return Esp32BootCounterResult{false, nextBootCount, "failed to save boot counter to NVS"};
  }
  return Esp32BootCounterResult{true, nextBootCount, ""};
}

}  // namespace bee_thing
