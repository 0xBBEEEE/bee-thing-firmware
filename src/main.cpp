#include <Arduino.h>
#include <esp_mac.h>
#include <esp_sleep.h>
#include <esp_system.h>
#if defined(BEE_CONFIG_PORTAL)
#include <WiFi.h>
#endif

#include <cstdio>
#include <cstdint>
#include <sstream>
#include <string>

#include "bee_thing/core/Calibration.h"
#include "bee_thing/core/ConfigCli.h"
#include "bee_thing/core/Config.h"
#include "bee_thing/core/ConfigStore.h"
#include "bee_thing/core/FirmwareApp.h"
#include "boards/BoardProfile.h"
#include "config/Esp32ConfigHardware.h"
#include "config/Esp32NvsBootCounter.h"
#include "config/Esp32NvsRuntimeConfigStore.h"
#include "config/SerialConfigCli.h"
#if defined(BEE_CONFIG_PORTAL)
#include "config/WifiConfigPortal.h"
#endif
#if defined(BEE_SENSOR_FIXED_WEIGHT)
#include "sensors/FixedWeightSensor.h"
#endif
#if defined(BEE_SENSOR_HX711)
#include "sensors/Hx711Sensor.h"
#endif
#if defined(BEE_SENSOR_MAX17048_BATTERY)
#include "sensors/Max17048BatterySensor.h"
#endif

#if defined(BEE_TRANSPORT_CELLULAR_HTTP) && defined(BEE_TRANSPORT_WIFI_HTTP)
#error "Only one Bee Thing transport can be selected in the current firmware app"
#endif

#if defined(BEE_SENSOR_FIXED_WEIGHT) && defined(BEE_SENSOR_HX711)
#error "Only one Bee Thing weight sensor can be selected in the current firmware app"
#endif

#if !defined(BEE_SENSOR_FIXED_WEIGHT) && !defined(BEE_SENSOR_HX711)
#error "A Bee Thing sensor must be selected"
#endif

#if defined(BEE_TRANSPORT_CELLULAR_HTTP)
#include "transports/CellularHttpTransport.h"
#elif defined(BEE_TRANSPORT_WIFI_HTTP)
#include "transports/WifiHttpTransport.h"
#else
#error "A Bee Thing transport must be selected"
#endif

#ifndef BEE_FIRMWARE_VERSION
#define BEE_FIRMWARE_VERSION "dev"
#endif

#ifndef BEE_HARDWARE_PROFILE
#define BEE_HARDWARE_PROFILE "esp32dev_wifi_hx711"
#endif

#ifndef BEE_WIFI_SSID
#define BEE_WIFI_SSID ""
#endif

#ifndef BEE_WIFI_PASSWORD
#define BEE_WIFI_PASSWORD ""
#endif

#ifndef BEE_CELLULAR_APN
#define BEE_CELLULAR_APN ""
#endif

#ifndef BEE_CELLULAR_USERNAME
#define BEE_CELLULAR_USERNAME ""
#endif

#ifndef BEE_CELLULAR_PASSWORD
#define BEE_CELLULAR_PASSWORD ""
#endif

#ifndef BEE_CELLULAR_SIM_PIN
#define BEE_CELLULAR_SIM_PIN ""
#endif

#ifndef BEE_INGRESS_URL
#define BEE_INGRESS_URL "http://localhost:8010/metrics"
#endif

#ifndef BEE_SCALE_TOKEN
#define BEE_SCALE_TOKEN ""
#endif

#ifndef BEE_HX711_DATA_PIN
#define BEE_HX711_DATA_PIN 4
#endif

#ifndef BEE_HX711_CLOCK_PIN
#define BEE_HX711_CLOCK_PIN 5
#endif

#ifndef BEE_HX711_SCALE_FACTOR
#define BEE_HX711_SCALE_FACTOR 1.0
#endif

#ifndef BEE_HX711_TARE_OFFSET
#define BEE_HX711_TARE_OFFSET 0.0
#endif

#ifndef BEE_FIXED_WEIGHT_KG
#define BEE_FIXED_WEIGHT_KG 0.0
#endif

#ifndef BEE_MAX17048_SDA_PIN
#define BEE_MAX17048_SDA_PIN -1
#endif

#ifndef BEE_MAX17048_SCL_PIN
#define BEE_MAX17048_SCL_PIN -1
#endif

#ifndef BEE_MAX17048_ALT_SDA_PIN
#define BEE_MAX17048_ALT_SDA_PIN -1
#endif

#ifndef BEE_MAX17048_ALT_SCL_PIN
#define BEE_MAX17048_ALT_SCL_PIN -1
#endif

#ifndef BEE_SLEEP_SECONDS
#define BEE_SLEEP_SECONDS 900
#endif

#ifndef BEE_MODEM_UART_RX_PIN
#define BEE_MODEM_UART_RX_PIN -1
#endif

#ifndef BEE_MODEM_UART_TX_PIN
#define BEE_MODEM_UART_TX_PIN -1
#endif

#ifndef BEE_MODEM_UART_BAUD
#define BEE_MODEM_UART_BAUD 115200
#endif

#ifndef BEE_MODEM_POWER_PIN
#define BEE_MODEM_POWER_PIN -1
#endif

#ifndef BEE_MODEM_POWER_ACTIVE_HIGH
#define BEE_MODEM_POWER_ACTIVE_HIGH 1
#endif

#ifndef BEE_MODEM_PWRKEY_PIN
#define BEE_MODEM_PWRKEY_PIN -1
#endif

#ifndef BEE_MODEM_PWRKEY_ACTIVE_LOW
#define BEE_MODEM_PWRKEY_ACTIVE_LOW 1
#endif

#ifndef BEE_CONFIG_PORTAL_AP_SSID
#define BEE_CONFIG_PORTAL_AP_SSID "BeeThing-Config"
#endif

#ifndef BEE_CONFIG_PORTAL_AP_PASSWORD
#define BEE_CONFIG_PORTAL_AP_PASSWORD "beething-config"
#endif

#ifndef BEE_CONFIG_PORTAL_BUTTON_HOLD_MS
#define BEE_CONFIG_PORTAL_BUTTON_HOLD_MS 2000
#endif

namespace {

constexpr std::uint32_t STATUS_LED_SETTLE_MS = 20;

// Build-time defaults are intentionally allowed to be incomplete. A blank token
// or transport credential makes validation fail and sends first boot into
// config mode.
bee_thing::FirmwareConfig buildDefaultConfig() {
  return bee_thing::FirmwareConfig{
      BEE_FIRMWARE_VERSION,
      BEE_HARDWARE_PROFILE,
      BEE_INGRESS_URL,
      BEE_SCALE_TOKEN,
      BEE_WIFI_SSID,
      BEE_WIFI_PASSWORD,
      BEE_CELLULAR_APN,
      BEE_CELLULAR_USERNAME,
      BEE_CELLULAR_PASSWORD,
      BEE_CELLULAR_SIM_PIN,
      BEE_HX711_SCALE_FACTOR,
      BEE_HX711_TARE_OFFSET,
      BEE_SLEEP_SECONDS,
      bee_thing::FIRMWARE_CONFIG_SCHEMA_VERSION,
  };
}

std::string chipId() {
  std::uint8_t mac[6] = {};
  if (esp_efuse_mac_get_default(mac) != ESP_OK) {
    return "unknown-chip";
  }

  char buffer[13] = {};
  std::snprintf(
      buffer,
      sizeof(buffer),
      "%02x%02x%02x%02x%02x%02x",
      mac[0],
      mac[1],
      mac[2],
      mac[3],
      mac[4],
      mac[5]
  );
  return std::string(buffer);
}

std::string messagePrefix(const bee_thing::FirmwareConfig& config) {
  return config.hardwareProfile + "-" + chipId();
}

// The config button is registered as the ext0 wake source before deep sleep.
// Treat it as a config request only when this boot really comes out of deep
// sleep; on some boards a manual reset can leave the RTC wake cause readable.
bool wokeFromConfigButton() {
  return esp_reset_reason() == ESP_RST_DEEPSLEEP && esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0;
}

// Keep the diagnostic reason in one place so serial logs and CLI show agree.
const char* configModeReason(
    bool loadOk,
    bool configFound,
    bool validationOk,
    bool configButtonPressed,
    bool configButtonWake
) {
  if (configButtonWake) {
    return "config button wakeup";
  }
  if (configButtonPressed) {
    return "config button pressed";
  }
  if (!loadOk) {
    return "runtime config load failed";
  }
  if (!configFound) {
    return "runtime config missing";
  }
  if (!validationOk) {
    return "runtime config invalid";
  }
  return "forced";
}

#if defined(BEE_SENSOR_MAX17048_BATTERY)
std::string batteryDiagnostics(bee_thing::Max17048BatterySensor& sensor) {
  const bee_thing::SensorResult result = sensor.read();
  if (!result.ok) {
    return "";
  }

  std::ostringstream stream;
  bool hasAnyValue = false;
  if (result.readings.batteryPct.has_value()) {
    stream << "battery.charge=" << *result.readings.batteryPct;
    hasAnyValue = true;
  }
  if (result.readings.batteryVoltageV.has_value()) {
    if (hasAnyValue) {
      stream << '\n';
    }
    stream << "battery.voltage=" << *result.readings.batteryVoltageV;
  }
  return stream.str();
}
#endif

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("Bee Thing boot");
  Serial.flush();

  bee_thing::FirmwareConfig defaults = buildDefaultConfig();
  const bee_thing::BoardProfile boardProfile = bee_thing::buildBoardProfile();
  bee_thing::Esp32ConfigHardware hardware(boardProfile.configHardwarePins);
  hardware.begin();

  // Load and validate runtime configuration before touching sensors or network.
  bee_thing::Esp32NvsRuntimeConfigStore store;
  bee_thing::ConfigLoadResult loadResult = store.load(defaults);
  bee_thing::FirmwareConfig config = loadResult.config;
  const bee_thing::FirmwareConfigValidationResult validation = bee_thing::validateFirmwareConfig(config);

  // Config mode is explicit for normal boots, but automatic when the device is
  // not provisioned yet. That keeps secrets out of build flags while preserving
  // low-power behavior after setup.
  const bool configButtonPressed = hardware.isConfigRequested();
  const bool configButtonWake = wokeFromConfigButton();
  bool enterConfigMode =
      !loadResult.ok || !loadResult.found || !validation.ok || configButtonPressed || configButtonWake;

#ifdef BEE_CONFIG_ONLY
  // Useful for factory/provisioning builds that should never take a measurement.
  enterConfigMode = true;
#endif

  if (!loadResult.ok) {
    Serial.println(loadResult.error.c_str());
  }
  if (loadResult.ok && loadResult.found && !validation.ok) {
    Serial.println(validation.error.c_str());
  }

  if (enterConfigMode) {
    const char* reason =
        configModeReason(loadResult.ok, loadResult.found, validation.ok, configButtonPressed, configButtonWake);
    Serial.print("Entering config mode: ");
    Serial.println(reason);

    // Stay awake until the user fixes config, asks to run, or reboots.
    hardware.set(validation.ok ? bee_thing::StatusIndicatorState::Config : bee_thing::StatusIndicatorState::Warning);
#if defined(BEE_SENSOR_MAX17048_BATTERY)
    bee_thing::Max17048BatterySensor configBatterySensor(
        BEE_MAX17048_SDA_PIN,
        BEE_MAX17048_SCL_PIN,
        BEE_MAX17048_ALT_SDA_PIN,
        BEE_MAX17048_ALT_SCL_PIN,
        false
    );
    if (!configBatterySensor.begin()) {
      Serial.println("Battery: config-mode diagnostics unavailable");
    }
    bee_thing::ConfigCli configCli(
        store,
        defaults,
        config,
        reason,
        [&configBatterySensor]() { return batteryDiagnostics(configBatterySensor); }
    );
#else
    bee_thing::ConfigCli configCli(store, defaults, config, reason);
#endif
    bee_thing::SerialConfigCli serialCli(Serial, configCli, hardware);
#if defined(BEE_CONFIG_PORTAL)
    bee_thing::WifiConfigPortal wifiPortal(configCli, hardware);
#endif

#ifdef BEE_CONFIG_ONLY
    // In config-only firmware, the run command validates config but does not
    // leave config mode. Reboot remains available for recovery.
    while (true) {
      const bee_thing::SerialConfigCliResult cliResult = serialCli.run();
      if (cliResult.shouldReboot) {
        ESP.restart();
      }
    }
#else
    // In normal firmware, serial and WiFi config transports can be polled
    // together. The WiFi portal starts only after a physical long press, keeping
    // reconfiguration gated by board access.
    serialCli.beginSession();
    bee_thing::SerialConfigCliResult cliResult{false, false};
#if defined(BEE_CONFIG_PORTAL)
    bool portalButtonWasPressed = false;
    std::uint32_t portalButtonPressedAt = 0;
#endif
    while (!cliResult.shouldRun && !cliResult.shouldReboot) {
      cliResult = serialCli.poll();
#if defined(BEE_CONFIG_PORTAL)
      if (!wifiPortal.isActive()) {
        if (hardware.isConfigRequested()) {
          if (!portalButtonWasPressed) {
            portalButtonWasPressed = true;
            portalButtonPressedAt = millis();
          } else if (millis() - portalButtonPressedAt >= BEE_CONFIG_PORTAL_BUTTON_HOLD_MS) {
            if (wifiPortal.begin(BEE_CONFIG_PORTAL_AP_SSID, BEE_CONFIG_PORTAL_AP_PASSWORD)) {
              Serial.print("Config portal active: ssid=");
              Serial.print(BEE_CONFIG_PORTAL_AP_SSID);
              Serial.print(" url=http://");
              Serial.println(WiFi.softAPIP());
            } else {
              Serial.println("Config portal failed to start");
              portalButtonWasPressed = false;
            }
          }
        } else {
          portalButtonWasPressed = false;
        }
      }

      wifiPortal.poll();
      const bee_thing::WifiConfigPortalResult portalResult = wifiPortal.result();
      if (portalResult.shouldRun || portalResult.shouldReboot) {
        cliResult = bee_thing::SerialConfigCliResult{portalResult.shouldRun, portalResult.shouldReboot};
      }
      if (wifiPortal.isActive()) {
        hardware.animateConfigPortal(millis());
      }
#endif
      delay(10);
    }
    if (cliResult.shouldReboot) {
      ESP.restart();
    }
#if defined(BEE_CONFIG_PORTAL)
    if (wifiPortal.isActive()) {
      delay(250);
    }
    wifiPortal.stop();
#endif
    config = configCli.config();
    hardware.set(bee_thing::StatusIndicatorState::Off);
#endif
  }

  // Sensor and transport wiring happens after config mode so runtime
  // calibration and credentials can be edited before the first measurement
  // cycle.
#if defined(BEE_SENSOR_FIXED_WEIGHT)
  bee_thing::FixedWeightSensor weightSensor(BEE_FIXED_WEIGHT_KG);
#elif defined(BEE_SENSOR_HX711)
  bee_thing::Hx711Sensor weightSensor(
      BEE_HX711_DATA_PIN,
      BEE_HX711_CLOCK_PIN,
      bee_thing::LinearCalibration(config.hx711ScaleFactor, config.hx711TareOffset)
  );
#endif
#if defined(BEE_SENSOR_MAX17048_BATTERY)
  bee_thing::Max17048BatterySensor batterySensor(
      BEE_MAX17048_SDA_PIN,
      BEE_MAX17048_SCL_PIN,
      BEE_MAX17048_ALT_SDA_PIN,
      BEE_MAX17048_ALT_SCL_PIN
  );
#endif
#if defined(BEE_TRANSPORT_CELLULAR_HTTP)
  bee_thing::CellularHttpTransport transport(
      bee_thing::CellularModemPins{
          BEE_MODEM_UART_RX_PIN,
          BEE_MODEM_UART_TX_PIN,
          BEE_MODEM_POWER_PIN,
          BEE_MODEM_POWER_ACTIVE_HIGH != 0,
          BEE_MODEM_PWRKEY_PIN,
          BEE_MODEM_PWRKEY_ACTIVE_LOW != 0,
      },
      BEE_MODEM_UART_BAUD,
      config.cellularApn,
      config.cellularUsername,
      config.cellularPassword,
      config.cellularSimPin,
      config.ingressUrl,
      config.scaleToken
  );
  constexpr const char* networkType = "cellular";
#else
  bee_thing::WifiHttpTransport transport(config.wifiSsid, config.wifiPassword, config.ingressUrl, config.scaleToken);
  constexpr const char* networkType = "wifi";
#endif
  bee_thing::Esp32NvsBootCounter bootCounter;
  const bee_thing::Esp32BootCounterResult bootCounterResult = bootCounter.next();
  if (!bootCounterResult.ok) {
    Serial.println(bootCounterResult.error.c_str());
  }

  bee_thing::Sensor* sensors[] = {
      &weightSensor,
#if defined(BEE_SENSOR_MAX17048_BATTERY)
      &batterySensor,
#endif
  };
  constexpr std::size_t sensorCount = sizeof(sensors) / sizeof(sensors[0]);
  bee_thing::DeviceInfo device{
      config.firmwareVersion,
      config.hardwareProfile,
      networkType,
  };
  bee_thing::FirmwareApp app(sensors, sensorCount, transport, device, messagePrefix(config), bootCounterResult.bootCount);

  // Run one measurement cycle, report status, then return to deep sleep.
  const bool started = app.begin();
  if (!started) {
    hardware.set(bee_thing::StatusIndicatorState::Error);
    Serial.println("Bee Thing firmware startup failed");
  } else {
    const bee_thing::FirmwareRunResult result = app.runOnce();
    hardware.set(result.ok ? bee_thing::StatusIndicatorState::Normal : bee_thing::StatusIndicatorState::Error);
    Serial.println(result.ok ? "Bee Thing measurement sent" : result.error.c_str());
  }

  // Arm button and timer wakeups for the next boot.
  hardware.enableDeepSleepWakeup();
  delay(100);
  hardware.set(bee_thing::StatusIndicatorState::Off);
  delay(STATUS_LED_SETTLE_MS);
  esp_sleep_enable_timer_wakeup(static_cast<std::uint64_t>(config.measurementIntervalSeconds) * 1000000ULL);
  esp_deep_sleep_start();
}

void loop() {}
