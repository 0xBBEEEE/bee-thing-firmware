#include "bee_thing/core/Transport.h"

#include <utility>

namespace bee_thing {

TransportResult TransportResult::delivered(int statusCode) {
  return TransportResult{true, statusCode, ""};
}

TransportResult TransportResult::failed(std::string error, int statusCode) {
  return TransportResult{false, statusCode, std::move(error)};
}

}  // namespace bee_thing
