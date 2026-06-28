#if defined(BEE_CONFIG_PORTAL)

#include "config/WifiConfigPortal.h"

#include <WiFi.h>

#include <cstddef>

namespace bee_thing {
namespace {

struct PortalField {
  const char* key;
  const char* label;
  const char* type;
  bool secret;
};

struct PortalSection {
  const char* title;
  const PortalField* fields;
  std::size_t fieldCount;
};

constexpr PortalField PORTAL_FIELDS[] = {
    {"ingress.url", "Ingress URL", "url", false},
    {"scale.token", "Scale token", "password", true},
    {"wifi.ssid", "WiFi SSID", "text", false},
    {"wifi.password", "WiFi password", "password", true},
    {"cellular.apn", "Cellular APN", "text", false},
    {"cellular.username", "Cellular username", "text", false},
    {"cellular.password", "Cellular password", "password", true},
    {"cellular.sim_pin", "SIM PIN", "password", true},
    {"hx711.scale_factor", "HX711 scale factor", "number", false},
    {"hx711.tare_offset", "HX711 tare offset", "number", false},
    {"sleep.seconds", "Sleep interval seconds", "number", false},
};

constexpr PortalField INGRESS_FIELDS[] = {
    {"ingress.url", "Ingress URL", "url", false},
    {"scale.token", "Scale token", "password", true},
};

constexpr PortalField WIFI_FIELDS[] = {
    {"wifi.ssid", "WiFi SSID", "text", false},
    {"wifi.password", "WiFi password", "password", true},
};

constexpr PortalField CELLULAR_FIELDS[] = {
    {"cellular.apn", "Cellular APN", "text", false},
    {"cellular.username", "Cellular username", "text", false},
    {"cellular.password", "Cellular password", "password", true},
    {"cellular.sim_pin", "SIM PIN", "password", true},
};

constexpr PortalField HX711_FIELDS[] = {
    {"hx711.scale_factor", "Scale factor", "number", false},
    {"hx711.tare_offset", "Tare offset", "number", false},
};

constexpr PortalField DEVICE_FIELDS[] = {
    {"sleep.seconds", "Sleep interval seconds", "number", false},
};

constexpr PortalSection PORTAL_SECTIONS[] = {
    {"Ingress", INGRESS_FIELDS, sizeof(INGRESS_FIELDS) / sizeof(INGRESS_FIELDS[0])},
    {"WiFi", WIFI_FIELDS, sizeof(WIFI_FIELDS) / sizeof(WIFI_FIELDS[0])},
    {"Cellular", CELLULAR_FIELDS, sizeof(CELLULAR_FIELDS) / sizeof(CELLULAR_FIELDS[0])},
    {"HX711", HX711_FIELDS, sizeof(HX711_FIELDS) / sizeof(HX711_FIELDS[0])},
    {"Device", DEVICE_FIELDS, sizeof(DEVICE_FIELDS) / sizeof(DEVICE_FIELDS[0])},
};

[[nodiscard]] String htmlEscape(const String& value) {
  String escaped;
  escaped.reserve(value.length());
  for (std::size_t index = 0; index < value.length(); ++index) {
    const char character = value[index];
    if (character == '&') {
      escaped += F("&amp;");
    } else if (character == '<') {
      escaped += F("&lt;");
    } else if (character == '>') {
      escaped += F("&gt;");
    } else if (character == '"') {
      escaped += F("&quot;");
    } else {
      escaped += character;
    }
  }
  return escaped;
}

[[nodiscard]] String stripOkPrefix(const String& response) {
  if (response.startsWith("OK\n")) {
    return response.substring(3);
  }
  if (response.startsWith("OK ")) {
    return response.substring(3);
  }
  if (response.startsWith("ERR ")) {
    return response.substring(4);
  }
  return response;
}

[[nodiscard]] String configValue(const FirmwareConfig& config, const char* key) {
  if (strcmp(key, "ingress.url") == 0) {
    return String(config.ingressUrl.c_str());
  }
  if (strcmp(key, "scale.token") == 0) {
    return String(config.scaleToken.c_str());
  }
  if (strcmp(key, "wifi.ssid") == 0) {
    return String(config.wifiSsid.c_str());
  }
  if (strcmp(key, "wifi.password") == 0) {
    return String(config.wifiPassword.c_str());
  }
  if (strcmp(key, "cellular.apn") == 0) {
    return String(config.cellularApn.c_str());
  }
  if (strcmp(key, "cellular.username") == 0) {
    return String(config.cellularUsername.c_str());
  }
  if (strcmp(key, "cellular.password") == 0) {
    return String(config.cellularPassword.c_str());
  }
  if (strcmp(key, "cellular.sim_pin") == 0) {
    return String(config.cellularSimPin.c_str());
  }
  if (strcmp(key, "hx711.scale_factor") == 0) {
    return String(config.hx711ScaleFactor, 6);
  }
  if (strcmp(key, "hx711.tare_offset") == 0) {
    return String(config.hx711TareOffset, 6);
  }
  if (strcmp(key, "sleep.seconds") == 0) {
    return String(config.measurementIntervalSeconds);
  }
  return "";
}

}  // namespace

WifiConfigPortal::WifiConfigPortal(ConfigCli& cli, StatusIndicator& indicator)
    : cli_(cli), indicator_(indicator), server_(80), active_(false), result_{false, false}, lastMessage_("") {}

bool WifiConfigPortal::begin(const char* ssid, const char* password) {
  if (active_) {
    return true;
  }

  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(ssid, password)) {
    lastMessage_ = F("Failed to start WiFi access point.");
    return false;
  }

  registerRoutes();
  server_.begin();
  active_ = true;
  result_ = WifiConfigPortalResult{false, false};
  lastMessage_ = String(F("Portal active at http://")) + WiFi.softAPIP().toString();
  indicator_.set(StatusIndicatorState::ConfigPortal);
  return true;
}

void WifiConfigPortal::stop() {
  if (!active_) {
    return;
  }
  server_.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  active_ = false;
}

void WifiConfigPortal::poll() {
  if (!active_) {
    return;
  }
  server_.handleClient();
}

bool WifiConfigPortal::isActive() const {
  return active_;
}

WifiConfigPortalResult WifiConfigPortal::result() const {
  return result_;
}

void WifiConfigPortal::registerRoutes() {
  server_.on("/", HTTP_GET, [this]() { handleDiagnostics(); });
  server_.on("/config", HTTP_GET, [this]() { handleConfigForm(); });
  server_.on("/save", HTTP_POST, [this]() { handleSave(); });
  server_.on("/run", HTTP_POST, [this]() { handleRun(); });
  server_.on("/factory-reset", HTTP_POST, [this]() { handleFactoryReset(); });
  server_.onNotFound([this]() { redirectTo("/"); });
}

void WifiConfigPortal::handleDiagnostics() {
  server_.send(200, "text/html", renderPage("Diagnostics", renderDiagnosticsBody(lastMessage_)));
}

void WifiConfigPortal::handleConfigForm() {
  server_.send(200, "text/html", renderPage("Configuration", renderConfigFormBody(lastMessage_)));
}

void WifiConfigPortal::handleSave() {
  for (const PortalField& field : PORTAL_FIELDS) {
    if (!server_.hasArg(field.key)) {
      continue;
    }

    const String value = server_.arg(field.key);
    if (field.secret && value.length() == 0) {
      continue;
    }

    const ConfigCommandResult result = cli_.set(field.key, value.c_str());
    if (!result.ok) {
      lastMessage_ = stripOkPrefix(String(result.response.c_str()));
      server_.send(400, "text/html", renderPage("Configuration", renderConfigFormBody(lastMessage_)));
      return;
    }
  }

  const ConfigCommandResult result = cli_.execute("save");
  lastMessage_ = stripOkPrefix(String(result.response.c_str()));
  if (!result.ok) {
    server_.send(400, "text/html", renderPage("Configuration", renderConfigFormBody(lastMessage_)));
    return;
  }
  redirectTo("/");
}

void WifiConfigPortal::handleRun() {
  const ConfigCommandResult commandResult = cli_.execute("run");
  lastMessage_ = stripOkPrefix(String(commandResult.response.c_str()));
  if (commandResult.ok) {
    result_.shouldRun = commandResult.shouldRun;
    result_.shouldReboot = commandResult.shouldReboot;
  }
  server_.send(commandResult.ok ? 200 : 400, "text/html", renderPage("Diagnostics", renderDiagnosticsBody(lastMessage_)));
}

void WifiConfigPortal::handleFactoryReset() {
  const ConfigCommandResult result = cli_.execute("factory-reset");
  lastMessage_ = stripOkPrefix(String(result.response.c_str()));
  redirectTo("/");
}

void WifiConfigPortal::redirectTo(const char* path) {
  server_.sendHeader("Location", path);
  server_.send(303, "text/plain", "");
}

String WifiConfigPortal::renderPage(const String& title, const String& body) const {
  String page;
  page.reserve(8000);
  page += F("<!doctype html><html lang=\"en\"><head><meta charset=\"utf-8\">");
  page += F("<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">");
  page += F("<title>bee-config - ");
  page += htmlEscape(title);
  page += F("</title><style>");
  page += F(":root{font-family:system-ui,-apple-system,BlinkMacSystemFont,'Segoe UI',sans-serif;color:#172026;background:#f5f7f8}");
  page += F("body{margin:0}.wrap{max-width:760px;margin:0 auto;padding:24px 16px 40px}");
  page += F("header{display:flex;align-items:flex-start;justify-content:space-between;gap:12px;margin-bottom:18px;flex-wrap:wrap}");
  page += F("h1{font-size:24px;margin:0}nav{display:flex;gap:8px;flex-wrap:wrap;max-width:100%}");
  page += F("nav a{color:#076678;text-decoration:none;font-weight:700;border:1px solid #c8d4d8;border-radius:6px;padding:8px 10px}");
  page += F(".panel{background:white;border:1px solid #d8e0e3;border-radius:8px;padding:18px;margin:14px 0}");
  page += F(".subpanel{border-top:1px solid #e2e9ec;padding-top:12px;margin-top:18px}.subpanel h3{font-size:16px;margin:0 0 4px}");
  page += F(".msg{border-left:4px solid #0794a6;background:#eefcff;padding:10px 12px;margin-bottom:14px}");
  page += F(".help{color:#53666d;font-size:14px;line-height:1.45;margin:8px 0 0}");
  page += F("pre{white-space:pre-wrap;word-break:break-word;margin:0;font-size:14px;line-height:1.45}");
  page += F("label{display:block;font-size:13px;font-weight:700;margin:14px 0 6px}");
  page += F("input{width:100%;box-sizing:border-box;border:1px solid #bdc8cd;border-radius:6px;padding:10px;font-size:16px}");
  page += F(".hint{font-size:12px;color:#607076;margin-top:4px}");
  page += F(".actions{display:flex;flex-wrap:wrap;gap:10px;margin-top:18px}");
  page += F("button,.button{border:0;border-radius:6px;background:#076678;color:white;padding:10px 14px;font-weight:700;font-size:15px;text-decoration:none}");
  page += F(".secondary{background:#53666d}.danger{background:#a63b2d}");
  page += F("@media(max-width:420px){.wrap{padding:18px 12px 34px}header{display:block}nav{margin-top:12px}nav a{flex:1;text-align:center}}");
  page += F("</style></head><body><div class=\"wrap\"><header><h1>bee-config</h1><nav><a href=\"/\">Diagnostics</a><a href=\"/config\">Configuration</a></nav></header>");
  page += F("<main><h2>");
  page += htmlEscape(title);
  page += F("</h2>");
  page += body;
  page += F("</main></div></body></html>");
  return page;
}

String WifiConfigPortal::renderDiagnosticsBody(const String& message) const {
  const ConfigCommandResult show = cli_.execute("show");
  const ConfigCommandResult validation = cli_.execute("validate");

  String body;
  body += renderMessage(message);
  body += F("<section class=\"panel\"><h2>Status</h2><pre>");
  body += htmlEscape(stripOkPrefix(String(show.response.c_str())));
  body += F("\nvalidation=");
  body += validation.ok ? F("ok") : htmlEscape(stripOkPrefix(String(validation.response.c_str())));
  body += F("</pre></section>");
  body += F("<section class=\"panel\"><h2>Run</h2>");
  body += F("<p class=\"help\">Run exits configuration mode, turns the WiFi portal off, and starts the normal measurement cycle.</p>");
  body += F("<form method=\"post\" action=\"/run\" class=\"actions\">");
  body += F("<a class=\"button secondary\" href=\"/config\">Open configuration</a>");
  body += F("<button type=\"submit\">Run measurement cycle</button>");
  body += F("</form></section>");
  return body;
}

String WifiConfigPortal::renderConfigFormBody(const String& message) const {
  const FirmwareConfig& config = cli_.config();
  String body;
  body += renderMessage(message);
  body += F("<section class=\"panel\"><form method=\"post\" action=\"/save\">");
  for (const PortalSection& section : PORTAL_SECTIONS) {
    body += F("<div class=\"subpanel\"><h3>");
    body += section.title;
    body += F("</h3>");
    for (std::size_t index = 0; index < section.fieldCount; ++index) {
      const PortalField& field = section.fields[index];
      body += F("<label for=\"");
      body += field.key;
      body += F("\">");
      body += field.label;
      body += F("</label><input id=\"");
      body += field.key;
      body += F("\" name=\"");
      body += field.key;
      body += F("\" type=\"");
      body += field.type;
      body += F("\"");
      if (!field.secret) {
        body += F(" value=\"");
        body += htmlEscape(configValue(config, field.key));
        body += F("\"");
      } else {
        body += F(" placeholder=\"Leave blank to keep current value\"");
      }
      if (strcmp(field.type, "number") == 0) {
        body += F(" step=\"any\"");
      }
      body += F(">");
      if (field.secret) {
        body += F("<div class=\"hint\">Secret values are not displayed by the portal.</div>");
      }
    }
    body += F("</div>");
  }
  body += F("<div class=\"actions\"><button type=\"submit\">Save configuration</button>");
  body += F("<a class=\"button secondary\" href=\"/\">Cancel</a></div></form></section>");
  body += F("<section class=\"panel\"><form method=\"post\" action=\"/factory-reset\" class=\"actions\">");
  body += F("<button class=\"danger\" type=\"submit\">Factory reset</button></form></section>");
  return body;
}

String WifiConfigPortal::renderMessage(const String& message) const {
  if (message.length() == 0) {
    return "";
  }
  return String(F("<div class=\"msg\">")) + htmlEscape(message) + F("</div>");
}

}  // namespace bee_thing

#endif
