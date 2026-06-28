#pragma once

#if defined(BEE_CONFIG_PORTAL)

#include <Arduino.h>
#include <WebServer.h>

#include "bee_thing/core/ConfigCli.h"
#include "bee_thing/core/ConfigMode.h"

namespace bee_thing {

struct WifiConfigPortalResult {
  bool shouldRun;
  bool shouldReboot;
};

// HTTP configuration surface served by the ESP32 while the board is in config
// mode. Command semantics stay in ConfigCli so serial and WiFi configuration
// share validation, persistence, and run/reboot behavior.
class WifiConfigPortal {
 public:
  WifiConfigPortal(ConfigCli& cli, StatusIndicator& indicator);

  [[nodiscard]] bool begin(const char* ssid, const char* password);
  void stop();
  void poll();

  [[nodiscard]] bool isActive() const;
  [[nodiscard]] WifiConfigPortalResult result() const;

 private:
  void registerRoutes();
  void handleDiagnostics();
  void handleConfigForm();
  void handleSave();
  void handleRun();
  void handleFactoryReset();
  void redirectTo(const char* path);

  [[nodiscard]] String renderPage(const String& title, const String& body) const;
  [[nodiscard]] String renderDiagnosticsBody(const String& message) const;
  [[nodiscard]] String renderConfigFormBody(const String& message) const;
  [[nodiscard]] String renderMessage(const String& message) const;

  ConfigCli& cli_;
  StatusIndicator& indicator_;
  WebServer server_;
  bool active_;
  WifiConfigPortalResult result_;
  String lastMessage_;
};

}  // namespace bee_thing

#endif
