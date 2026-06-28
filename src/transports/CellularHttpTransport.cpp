#if defined(BEE_TRANSPORT_CELLULAR_HTTP)

#include "transports/CellularHttpTransport.h"

#include <Arduino.h>
#include <cstdlib>
#include <utility>

#include "bee_thing/protocol/BeeThingJsonPayload.h"

namespace bee_thing {
namespace {

constexpr long NETWORK_CONNECT_TIMEOUT_MS = 180000L;
constexpr std::uint32_t SHORT_MODEM_COMMAND_TIMEOUT_MS = 5000;
constexpr std::uint32_t PDP_CONTEXT_TIMEOUT_MS = 60000;
constexpr std::uint32_t SOCKET_SERVICE_TIMEOUT_MS = 30000;
constexpr int DEFAULT_HTTP_PORT = 80;

struct ParsedHttpUrl {
  std::string host;
  std::string path;
  int port;
};

[[nodiscard]] bool parseHttpUrl(const std::string& url, ParsedHttpUrl& parsed) {
  constexpr const char* HTTP_PREFIX = "http://";
  constexpr std::size_t HTTP_PREFIX_LENGTH = 7;

  if (url.rfind(HTTP_PREFIX, 0) != 0) {
    return false;
  }

  const std::size_t hostStart = HTTP_PREFIX_LENGTH;
  const std::size_t pathStart = url.find('/', hostStart);
  const std::string authority =
      pathStart == std::string::npos ? url.substr(hostStart) : url.substr(hostStart, pathStart - hostStart);
  if (authority.empty()) {
    return false;
  }

  const std::size_t portSeparator = authority.find(':');
  if (portSeparator == std::string::npos) {
    parsed.host = authority;
    parsed.port = DEFAULT_HTTP_PORT;
  } else {
    parsed.host = authority.substr(0, portSeparator);
    parsed.port = std::atoi(authority.substr(portSeparator + 1).c_str());
    if (parsed.host.empty() || parsed.port <= 0) {
      return false;
    }
  }
  parsed.path = pathStart == std::string::npos ? "/" : url.substr(pathStart);
  return true;
}

[[nodiscard]] const char* simStatusName(SimStatus status) {
  switch (status) {
    case SIM_READY:
      return "ready";
    case SIM_LOCKED:
      return "locked";
    case SIM_ERROR:
      return "error";
    default:
      return "unknown";
  }
}

[[nodiscard]] String toAtStringLiteral(const std::string& value) {
  String escaped;
  escaped.reserve(value.length());
  for (const char character : value) {
    if (character == '"' || character == '\\') {
      escaped += '\\';
    }
    escaped += character;
  }
  return escaped;
}

[[nodiscard]] String maskIdentifier(const String& value) {
  constexpr unsigned int VISIBLE_EDGE_LENGTH = 3;
  if (value.length() <= VISIBLE_EDGE_LENGTH * 2) {
    return value;
  }
  return value.substring(0, VISIBLE_EDGE_LENGTH) + "..." + value.substring(value.length() - VISIBLE_EDGE_LENGTH);
}

[[nodiscard]] String maskIdentifiersInModemInfo(String modemInfo) {
  const int imeiLabelStart = modemInfo.indexOf("IMEI: ");
  if (imeiLabelStart < 0) {
    return modemInfo;
  }

  const int imeiStart = imeiLabelStart + String("IMEI: ").length();
  int imeiEnd = modemInfo.indexOf(' ', imeiStart);
  if (imeiEnd < 0) {
    imeiEnd = modemInfo.length();
  }

  const String imei = modemInfo.substring(imeiStart, imeiEnd);
  modemInfo = modemInfo.substring(0, imeiStart) + maskIdentifier(imei) + modemInfo.substring(imeiEnd);
  return modemInfo;
}

}  // namespace

CellularHttpTransport::CellularHttpTransport(
    CellularModemPins pins,
    std::uint32_t uartBaud,
    std::string apn,
    std::string username,
    std::string password,
    std::string simPin,
    std::string ingressUrl,
    std::string scaleToken
)
    : pins_(pins),
      uartBaud_(uartBaud),
      apn_(std::move(apn)),
      username_(std::move(username)),
      password_(std::move(password)),
      simPin_(std::move(simPin)),
      ingressUrl_(std::move(ingressUrl)),
      scaleToken_(std::move(scaleToken)),
      serial_(1),
      modem_(serial_),
      packetDataReady_(false) {}

const char* CellularHttpTransport::name() const {
  return "cellular_http";
}

bool CellularHttpTransport::begin() {
  Serial.println("Cellular: powering modem");
  powerOnModem();
  if (!startSerial()) {
    Serial.println("Cellular: modem UART pins are not configured");
    return false;
  }

  Serial.println("Cellular: probing modem");
  if (!modem_.testAT(10000L)) {
    Serial.println("Cellular: modem did not answer AT");
    return false;
  }
  Serial.println("Cellular: modem answered AT");

  // Restart gives the modem a known state after a deep-sleep wake cycle.
  if (!modem_.restart()) {
    Serial.println("Cellular: modem restart failed, trying init");
    if (!modem_.init()) {
      Serial.println("Cellular: modem init failed");
      return false;
    }
  }
  const String modemInfo = maskIdentifiersInModemInfo(modem_.getModemInfo());
  Serial.print("Cellular: modem info=");
  Serial.println(modemInfo.isEmpty() ? "unavailable" : modemInfo);
  Serial.print("Cellular: IMEI=");
  Serial.println(maskIdentifier(modem_.getIMEI()));

  if (!simPin_.empty()) {
    Serial.println("Cellular: unlocking SIM with configured PIN");
    modem_.simUnlock(simPin_.c_str());
  }

  const SimStatus simStatus = modem_.getSimStatus();
  Serial.print("Cellular: SIM status=");
  Serial.println(simStatusName(simStatus));
  if (simStatus != SIM_READY) {
    Serial.println("Cellular: stopping before network registration because SIM is not ready");
    return false;
  }

  Serial.print("Cellular: SIM CCID=");
  Serial.println(maskIdentifier(modem_.getSimCCID()));
  Serial.println("Cellular: waiting for network registration");
  if (!modem_.waitForNetwork(NETWORK_CONNECT_TIMEOUT_MS, true)) {
    Serial.print("Cellular: network registration failed, signal=");
    Serial.println(modem_.getSignalQuality());
    return false;
  }
  Serial.print("Cellular: network registered, operator=");
  Serial.println(modem_.getOperator());

  if (!connectPacketData()) {
    return false;
  }
  if (!openSocketService()) {
    return false;
  }

  const IPAddress localIp = modem_.localIP();
  Serial.print("Cellular: packet data local_ip=");
  Serial.println(localIp);
  if (localIp == IPAddress(0, 0, 0, 0)) {
    Serial.println("Cellular: packet data did not report an IP before opening TCP");
  }
  packetDataReady_ = true;
  return true;
}

TransportResult CellularHttpTransport::send(const MeasurementEnvelope& envelope) {
  if (!packetDataReady_) {
    return TransportResult::failed("cellular data is not connected");
  }

  ParsedHttpUrl url;
  if (!parseHttpUrl(ingressUrl_, url)) {
    return TransportResult::failed("cellular transport supports http URLs only");
  }

  const std::string payload = buildBeeThingJsonPayload(envelope);
  // TinyGSM opens NETOPEN and then CIPOPEN too quickly for this modem. Keeping
  // the socket and HTTP exchange explicit avoids the observed "network not
  // opened" race.
  const std::string request = "POST " + url.path + " HTTP/1.1\r\nHost: " + url.host +
                              "\r\nConnection: close\r\nContent-Type: application/json\r\nAuthorization: Bearer " +
                              scaleToken_ + "\r\nContent-Length: " + std::to_string(payload.length()) + "\r\n\r\n" +
                              payload;

  Serial.print("Cellular: posting measurement to ");
  Serial.println(url.host.c_str());
  if (!openTcpConnection(url.host, url.port)) {
    return TransportResult::failed("cellular tcp open failed");
  }
  if (!sendTcpBytes(request)) {
    closeTcpConnection();
    return TransportResult::failed("cellular tcp send failed");
  }

  const int statusCode = readHttpStatus(5000);
  closeTcpConnection();
  Serial.print("Cellular: HTTP status=");
  Serial.println(statusCode);

  if (statusCode >= 200 && statusCode < 300) {
    return TransportResult::delivered(statusCode);
  }
  return TransportResult::failed("cellular http post failed", statusCode);
}

void CellularHttpTransport::powerOnModem() {
  if (pins_.powerPin >= 0) {
    pinMode(pins_.powerPin, OUTPUT);
    digitalWrite(pins_.powerPin, pins_.powerActiveHigh ? HIGH : LOW);
    delay(500);
  }

  if (pins_.pwrKeyPin >= 0) {
    pinMode(pins_.pwrKeyPin, OUTPUT);
    digitalWrite(pins_.pwrKeyPin, pins_.pwrKeyActiveLow ? LOW : HIGH);
    delay(1200);
    digitalWrite(pins_.pwrKeyPin, pins_.pwrKeyActiveLow ? HIGH : LOW);
    delay(3000);
  }
}

bool CellularHttpTransport::startSerial() {
  if (pins_.uartRxPin < 0 || pins_.uartTxPin < 0) {
    return false;
  }
  Serial.print("Cellular: opening UART rx=");
  Serial.print(pins_.uartRxPin);
  Serial.print(" tx=");
  Serial.print(pins_.uartTxPin);
  Serial.print(" baud=");
  Serial.println(uartBaud_);
  serial_.begin(uartBaud_, SERIAL_8N1, pins_.uartRxPin, pins_.uartTxPin);
  delay(200);
  return true;
}

bool CellularHttpTransport::connectPacketData() {
  if (apn_.empty()) {
    Serial.println("Cellular: connecting packet data with modem/SIM default APN");
  } else {
    Serial.println("Cellular: connecting packet data with configured APN");
    const String command = String("+CGDCONT=1,\"IP\",\"") + toAtStringLiteral(apn_) + '"';
    if (!sendAtCommand(command, "setting PDP context", SHORT_MODEM_COMMAND_TIMEOUT_MS)) {
      return false;
    }
  }

  if (!username_.empty() || !password_.empty()) {
    Serial.println("Cellular: username/password are configured but ignored by the A7672X AT path");
  }

  if (!sendAtCommand("+CGATT=1", "attaching packet service", PDP_CONTEXT_TIMEOUT_MS)) {
    return false;
  }
  if (!sendAtCommand("+CGACT=1,1", "activating PDP context", PDP_CONTEXT_TIMEOUT_MS)) {
    return false;
  }
  if (!sendAtCommand("+CIPRXGET=0", "using direct TCP RX mode", SHORT_MODEM_COMMAND_TIMEOUT_MS)) {
    return false;
  }
  if (!sendAtCommand("+CGPADDR=1", "checking local IP", SHORT_MODEM_COMMAND_TIMEOUT_MS)) {
    return false;
  }
  return sendAtCommand("+CDNSCFG=\"8.8.8.8\",\"8.8.4.4\"", "configuring DNS", SHORT_MODEM_COMMAND_TIMEOUT_MS);
}

bool CellularHttpTransport::openSocketService() {
  Serial.println("Cellular: opening TCP/IP stack");
  drainModemInput();
  serial_.print("AT+NETOPEN\r\n");

  String response;
  const NetworkOpenResult result = waitNetworkOpenResponse(SOCKET_SERVICE_TIMEOUT_MS, response);
  if (result == NetworkOpenResult::open || result == NetworkOpenResult::alreadyOpen) {
    const bool stateCheckOk = sendAtCommand("+NETOPEN?", "checking TCP/IP stack state", SHORT_MODEM_COMMAND_TIMEOUT_MS);
    (void)stateCheckOk;
    return true;
  }

  response.trim();
  Serial.print("Cellular: TCP/IP stack open ");
  Serial.println(result == NetworkOpenResult::timeout ? "timed out" : "failed");
  if (!response.isEmpty()) {
    Serial.print("Cellular: TCP/IP stack response=");
    Serial.println(response);
  }
  return false;
}

bool CellularHttpTransport::openTcpConnection(const std::string& host, int port) {
  Serial.print("Cellular: opening TCP connection to ");
  Serial.println(host.c_str());
  drainModemInput();
  serial_.print("AT+CIPOPEN=0,\"TCP\",\"");
  serial_.print(host.c_str());
  serial_.print("\",");
  serial_.print(port);
  serial_.print("\r\n");

  String response;
  const TcpOpenResult result = waitTcpOpenResponse(15000, response);
  response.trim();
  if (result == TcpOpenResult::open) {
    return true;
  }
  Serial.print("Cellular: TCP open ");
  Serial.println(result == TcpOpenResult::timeout ? "timed out" : "failed");
  if (!response.isEmpty()) {
    Serial.print("Cellular: TCP open response=");
    Serial.println(response);
  }
  return false;
}

bool CellularHttpTransport::sendTcpBytes(const std::string& data) {
  Serial.print("Cellular: sending HTTP request bytes=");
  Serial.println(data.length());
  drainModemInput();
  serial_.print("AT+CIPSEND=0,");
  serial_.print(data.length());
  serial_.print("\r\n");

  String response;
  if (!waitTcpSendPrompt(SHORT_MODEM_COMMAND_TIMEOUT_MS, response)) {
    response.trim();
    Serial.println("Cellular: TCP send prompt failed");
    if (!response.isEmpty()) {
      Serial.print("Cellular: TCP send prompt response=");
      Serial.println(response);
    }
    return false;
  }

  serial_.write(reinterpret_cast<const std::uint8_t*>(data.data()), data.length());
  serial_.flush();
  if (!waitTcpSendComplete(10000, response)) {
    response.trim();
    Serial.println("Cellular: TCP send completion failed");
    if (!response.isEmpty()) {
      Serial.print("Cellular: TCP send completion response=");
      Serial.println(response);
    }
    return false;
  }

  Serial.println("Cellular: HTTP request sent, waiting for response");
  return true;
}

int CellularHttpTransport::readHttpStatus(std::uint32_t timeoutMs) {
  String response;
  const std::uint32_t startedAt = millis();
  while (millis() - startedAt < timeoutMs) {
    while (serial_.available() > 0) {
      const char character = static_cast<char>(serial_.read());
      response += character;
      const int httpStart = response.indexOf("HTTP/1.");
      if (httpStart >= 0 && response.length() >= static_cast<unsigned int>(httpStart + 12)) {
        const int statusStart = httpStart + 9;
        return response.substring(statusStart, statusStart + 3).toInt();
      }
    }
    delay(10);
  }

  response.trim();
  Serial.println("Cellular: HTTP response timed out");
  if (!response.isEmpty()) {
    Serial.print("Cellular: HTTP response prefix=");
    Serial.println(response.substring(0, 120));
  }
  return -1;
}

void CellularHttpTransport::closeTcpConnection() {
  drainModemInput();
  serial_.print("AT+CIPCLOSE=0\r\n");
  const AtCommandResult result = waitAtFinalResponse(SHORT_MODEM_COMMAND_TIMEOUT_MS);
  (void)result;
}

bool CellularHttpTransport::sendAtCommand(const String& command, const char* stepName, std::uint32_t timeoutMs) {
  Serial.print("Cellular: ");
  Serial.println(stepName);
  drainModemInput();
  serial_.print("AT");
  serial_.print(command);
  serial_.print("\r\n");

  const AtCommandResult result = waitAtFinalResponse(timeoutMs);
  if (result == AtCommandResult::ok) {
    return true;
  }

  Serial.print("Cellular: ");
  Serial.print(stepName);
  Serial.println(result == AtCommandResult::timeout ? " timed out" : " failed");
  return false;
}

CellularHttpTransport::AtCommandResult CellularHttpTransport::waitAtFinalResponse(std::uint32_t timeoutMs) {
  String line;
  const std::uint32_t startedAt = millis();
  while (millis() - startedAt < timeoutMs) {
    while (serial_.available() > 0) {
      const char character = static_cast<char>(serial_.read());
      if (character == '\r' || character == '\n') {
        line.trim();
        if (line == "OK" || line == "0") {
          return AtCommandResult::ok;
        }
        if (line == "ERROR" || line == "4" || line.startsWith("+CME ERROR") || line.startsWith("+CMS ERROR")) {
          return AtCommandResult::error;
        }
        line = "";
      } else {
        line += character;
      }
    }
    delay(10);
  }
  return AtCommandResult::timeout;
}

CellularHttpTransport::NetworkOpenResult CellularHttpTransport::waitNetworkOpenResponse(
    std::uint32_t timeoutMs,
    String& response
) {
  String line;
  const std::uint32_t startedAt = millis();
  while (millis() - startedAt < timeoutMs) {
    while (serial_.available() > 0) {
      const char character = static_cast<char>(serial_.read());
      response += character;
      if (character == '\r' || character == '\n') {
        line.trim();
        if (line.startsWith("+NETOPEN:")) {
          line.remove(0, String("+NETOPEN:").length());
          line.trim();
          return line == "0" ? NetworkOpenResult::open : NetworkOpenResult::failed;
        }
        if (line.indexOf("Network is already opened") >= 0 || line.indexOf("+IP ERROR:") >= 0) {
          return NetworkOpenResult::alreadyOpen;
        }
        if (line == "ERROR" || line == "4" || line.startsWith("+CME ERROR") || line.startsWith("+CMS ERROR")) {
          return NetworkOpenResult::failed;
        }
        line = "";
      } else {
        line += character;
      }
    }
    delay(10);
  }
  return NetworkOpenResult::timeout;
}

CellularHttpTransport::TcpOpenResult CellularHttpTransport::waitTcpOpenResponse(
    std::uint32_t timeoutMs,
    String& response
) {
  String line;
  const std::uint32_t startedAt = millis();
  while (millis() - startedAt < timeoutMs) {
    while (serial_.available() > 0) {
      const char character = static_cast<char>(serial_.read());
      response += character;
      if (character == '\r' || character == '\n') {
        line.trim();
        if (line.startsWith("+CIPOPEN:")) {
          line.remove(0, String("+CIPOPEN:").length());
          line.trim();
          return line == "0,0" ? TcpOpenResult::open : TcpOpenResult::failed;
        }
        if (line == "ERROR" || line == "4" || line.startsWith("+CME ERROR") || line.startsWith("+CMS ERROR")) {
          return TcpOpenResult::failed;
        }
        line = "";
      } else {
        line += character;
      }
    }
    delay(10);
  }
  return TcpOpenResult::timeout;
}

bool CellularHttpTransport::waitTcpSendPrompt(std::uint32_t timeoutMs, String& response) {
  const std::uint32_t startedAt = millis();
  while (millis() - startedAt < timeoutMs) {
    while (serial_.available() > 0) {
      const char character = static_cast<char>(serial_.read());
      response += character;
      if (character == '>') {
        return true;
      }
      if (response.indexOf("\r\nERROR\r\n") >= 0 || response.indexOf("+CME ERROR") >= 0 ||
          response.indexOf("+CMS ERROR") >= 0 || response.indexOf("\r\n4\r\n") >= 0) {
        return false;
      }
    }
    delay(10);
  }
  return false;
}

bool CellularHttpTransport::waitTcpSendComplete(std::uint32_t timeoutMs, String& response) {
  String line;
  const std::uint32_t startedAt = millis();
  while (millis() - startedAt < timeoutMs) {
    while (serial_.available() > 0) {
      const char character = static_cast<char>(serial_.read());
      response += character;
      if (character == '\r' || character == '\n') {
        line.trim();
        if (line == "OK" || line.startsWith("+CIPSEND:") || line.startsWith("DATA ACCEPT")) {
          return true;
        }
        if (line == "ERROR" || line == "4" || line.startsWith("+CME ERROR") || line.startsWith("+CMS ERROR")) {
          return false;
        }
        line = "";
      } else {
        line += character;
      }
    }
    delay(10);
  }
  return false;
}

void CellularHttpTransport::drainModemInput() {
  while (serial_.available() > 0) {
    serial_.read();
  }
}

}  // namespace bee_thing

#endif
