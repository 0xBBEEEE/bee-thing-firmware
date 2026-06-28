#pragma once

#include <HardwareSerial.h>
#include <TinyGsmClient.h>

#include <cstdint>
#include <string>

#include "bee_thing/core/Transport.h"

namespace bee_thing {

struct CellularModemPins {
  // ESP32 RX/TX pins wired to the modem UART.
  int uartRxPin;
  int uartTxPin;

  // Optional GPIO controlling the modem power rail. Use -1 when the board only
  // exposes a physical switch, or when power control is handled externally.
  int powerPin;
  bool powerActiveHigh;

  // Optional modem PWRKEY GPIO. Use -1 when it is not wired to the ESP32.
  int pwrKeyPin;
  bool pwrKeyActiveLow;
};

class CellularHttpTransport final : public Transport {
 public:
  CellularHttpTransport(
      CellularModemPins pins,
      std::uint32_t uartBaud,
      std::string apn,
      std::string username,
      std::string password,
      std::string simPin,
      std::string ingressUrl,
      std::string scaleToken
  );

  [[nodiscard]] const char* name() const override;
  [[nodiscard]] bool begin() override;
  [[nodiscard]] TransportResult send(const MeasurementEnvelope& envelope) override;

 private:
  void powerOnModem();
  [[nodiscard]] bool startSerial();
  [[nodiscard]] bool connectPacketData();
  [[nodiscard]] bool openSocketService();
  [[nodiscard]] bool openTcpConnection(const std::string& host, int port);
  [[nodiscard]] bool sendTcpBytes(const std::string& data);
  [[nodiscard]] int readHttpStatus(std::uint32_t timeoutMs);
  void closeTcpConnection();
  [[nodiscard]] bool sendAtCommand(const String& command, const char* stepName, std::uint32_t timeoutMs);
  enum class AtCommandResult { ok, error, timeout };
  enum class NetworkOpenResult { open, alreadyOpen, failed, timeout };
  enum class TcpOpenResult { open, failed, timeout };
  [[nodiscard]] AtCommandResult waitAtFinalResponse(std::uint32_t timeoutMs);
  [[nodiscard]] NetworkOpenResult waitNetworkOpenResponse(std::uint32_t timeoutMs, String& response);
  [[nodiscard]] TcpOpenResult waitTcpOpenResponse(std::uint32_t timeoutMs, String& response);
  [[nodiscard]] bool waitTcpSendPrompt(std::uint32_t timeoutMs, String& response);
  [[nodiscard]] bool waitTcpSendComplete(std::uint32_t timeoutMs, String& response);
  void drainModemInput();

  CellularModemPins pins_;
  std::uint32_t uartBaud_;
  std::string apn_;
  std::string username_;
  std::string password_;
  std::string simPin_;
  std::string ingressUrl_;
  std::string scaleToken_;
  HardwareSerial serial_;
  TinyGsm modem_;
  bool packetDataReady_;
};

}  // namespace bee_thing
