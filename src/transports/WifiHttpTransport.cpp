#if defined(BEE_TRANSPORT_WIFI_HTTP)

#include "transports/WifiHttpTransport.h"

#include <HTTPClient.h>
#include <WiFi.h>
#include <utility>

#include "bee_thing/protocol/BeeThingJsonPayload.h"

namespace bee_thing {
namespace {

constexpr int WIFI_CONNECT_TIMEOUT_MS = 15000;
constexpr int WIFI_CONNECT_POLL_MS = 250;

}  // namespace

WifiHttpTransport::WifiHttpTransport(
    std::string ssid,
    std::string password,
    std::string ingressUrl,
    std::string scaleToken
)
    : ssid_(std::move(ssid)),
      password_(std::move(password)),
      ingressUrl_(std::move(ingressUrl)),
      scaleToken_(std::move(scaleToken)) {}

const char* WifiHttpTransport::name() const {
  return "wifi_http";
}

bool WifiHttpTransport::begin() {
  // Join the configured WiFi network before the short wake cycle continues.
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid_.c_str(), password_.c_str());

  int elapsed = 0;
  while (WiFi.status() != WL_CONNECTED && elapsed < WIFI_CONNECT_TIMEOUT_MS) {
    delay(WIFI_CONNECT_POLL_MS);
    elapsed += WIFI_CONNECT_POLL_MS;
  }

  return WiFi.status() == WL_CONNECTED;
}

TransportResult WifiHttpTransport::send(const MeasurementEnvelope& envelope) {
  // Refuse to encode/send if the connection was lost after begin().
  if (WiFi.status() != WL_CONNECTED) {
    return TransportResult::failed("wifi is not connected");
  }

  HTTPClient http;
  if (!http.begin(ingressUrl_.c_str())) {
    return TransportResult::failed("http begin failed");
  }

  // Encode the neutral envelope as Bee Thing JSON and authenticate the scale.
  const std::string payload = buildBeeThingJsonPayload(envelope);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", ("Bearer " + scaleToken_).c_str());
  const int statusCode = http.POST(String(payload.c_str()));
  http.end();

  // Treat any 2xx response as accepted by the ingress.
  if (statusCode >= 200 && statusCode < 300) {
    return TransportResult::delivered(statusCode);
  }
  return TransportResult::failed("http post failed", statusCode);
}

}  // namespace bee_thing

#endif
