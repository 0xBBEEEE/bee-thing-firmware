#pragma once

#include <string>

#include "bee_thing/core/Transport.h"

namespace bee_thing {

// HTTP transport over ESP32 WiFi station mode.
//
// This transport owns Bee Thing JSON encoding and Authorization header details,
// keeping the core app independent from the public HTTP ingress contract.
class WifiHttpTransport final : public Transport {
 public:
  WifiHttpTransport(std::string ssid, std::string password, std::string ingressUrl, std::string scaleToken);

  [[nodiscard]] const char* name() const override;
  [[nodiscard]] bool begin() override;
  [[nodiscard]] TransportResult send(const MeasurementEnvelope& envelope) override;

 private:
  // Runtime network credentials and destination loaded from FirmwareConfig.
  std::string ssid_;
  std::string password_;
  std::string ingressUrl_;

  // Bearer token identifying the physical scale to the Bee Thing API.
  std::string scaleToken_;
};

}  // namespace bee_thing
