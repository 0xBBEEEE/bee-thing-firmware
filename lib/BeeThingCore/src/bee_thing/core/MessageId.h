#pragma once

#include <cstdint>
#include <string>

namespace bee_thing {

// Build a stable, sortable message ID from the hardware profile, boot counter,
// and per-boot sequence. The format is intentionally deterministic so native
// tests can assert exact IDs.
[[nodiscard]] std::string buildMessageId(const std::string& prefix, std::uint32_t bootCount, std::uint32_t sequence);

}  // namespace bee_thing
