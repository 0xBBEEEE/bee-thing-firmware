#include "bee_thing/core/MessageId.h"

#include <iomanip>
#include <sstream>

namespace bee_thing {

std::string buildMessageId(const std::string& prefix, std::uint32_t bootCount, std::uint32_t sequence) {
  std::ostringstream output;
  output << prefix << "-" << std::setw(8) << std::setfill('0') << bootCount << "-" << std::setw(8)
         << std::setfill('0') << sequence;
  return output.str();
}

}  // namespace bee_thing
