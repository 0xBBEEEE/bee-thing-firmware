#include <unity.h>

#include <cstring>

#include "bee_thing/core/ConfigCli.h"
#include "bee_thing/core/ConfigStore.h"

namespace {

bee_thing::FirmwareConfig defaultsConfig() {
  return bee_thing::FirmwareConfig{
      "fw",
      "profile",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      1.0,
      0.0,
      900,
      bee_thing::FIRMWARE_CONFIG_SCHEMA_VERSION,
  };
}

bee_thing::FirmwareConfig completeConfig() {
  return bee_thing::FirmwareConfig{
      "fw",
      "profile",
      "https://example.test/metrics",
      "bt_1234567890abcdef",
      "wifi",
      "secret-password",
      "internet",
      "cell-user",
      "cellular-secret",
      "1234",
      1234.0,
      42.0,
      900,
      bee_thing::FIRMWARE_CONFIG_SCHEMA_VERSION,
  };
}

}  // namespace

void test_cli_sets_validates_and_saves_runtime_config() {
  bee_thing::MemoryRuntimeConfigStore store;
  bee_thing::FirmwareConfig defaults = defaultsConfig();
  bee_thing::ConfigCli cli(store, defaults, defaults);

  TEST_ASSERT_TRUE(cli.execute("set wifi.ssid my-wifi").ok);
  TEST_ASSERT_TRUE(cli.execute("set wifi.password \"secret password\"").ok);
  TEST_ASSERT_TRUE(cli.execute("set cellular.apn internet").ok);
  TEST_ASSERT_TRUE(cli.execute("set ingress.url https://example.test/metrics").ok);
  TEST_ASSERT_TRUE(cli.execute("set scale.token bt_1234567890abcdef").ok);
  TEST_ASSERT_TRUE(cli.execute("set hx711.scale_factor 1234.5").ok);
  TEST_ASSERT_TRUE(cli.execute("set hx711.tare_offset 42").ok);
  TEST_ASSERT_TRUE(cli.execute("set sleep.seconds 600").ok);

  const bee_thing::ConfigCommandResult validate = cli.execute("validate");
  TEST_ASSERT_TRUE(validate.ok);
  TEST_ASSERT_EQUAL_STRING("OK", validate.response.c_str());

  const bee_thing::ConfigCommandResult save = cli.execute("save");
  TEST_ASSERT_TRUE(save.ok);

  const bee_thing::ConfigLoadResult loaded = store.load(defaults);
  TEST_ASSERT_TRUE(loaded.found);
  TEST_ASSERT_EQUAL_STRING("my-wifi", loaded.config.wifiSsid.c_str());
  TEST_ASSERT_EQUAL_STRING("secret password", loaded.config.wifiPassword.c_str());
  TEST_ASSERT_EQUAL_STRING("bt_1234567890abcdef", loaded.config.scaleToken.c_str());
  TEST_ASSERT_FLOAT_WITHIN(0.001F, 1234.5F, static_cast<float>(loaded.config.hx711ScaleFactor));
  TEST_ASSERT_EQUAL_UINT32(600, loaded.config.measurementIntervalSeconds);
}

void test_cli_masks_secrets_when_showing_config() {
  bee_thing::MemoryRuntimeConfigStore store;
  bee_thing::FirmwareConfig defaults = defaultsConfig();
  bee_thing::FirmwareConfig current = completeConfig();
  bee_thing::ConfigCli cli(store, defaults, current);

  const bee_thing::ConfigCommandResult result = cli.execute("show");

  TEST_ASSERT_TRUE(result.ok);
  TEST_ASSERT_NOT_NULL(strstr(result.response.c_str(), "config.mode.reason=unknown"));
  TEST_ASSERT_NOT_NULL(strstr(result.response.c_str(), "build.sensors="));
  TEST_ASSERT_NOT_NULL(strstr(result.response.c_str(), "build.transports="));
  TEST_ASSERT_NOT_NULL(strstr(result.response.c_str(), "scale.token=bt_...def"));
  TEST_ASSERT_NOT_NULL(strstr(result.response.c_str(), "wifi.password=sec...ord"));
  TEST_ASSERT_NOT_NULL(strstr(result.response.c_str(), "cellular.password=cel...ret"));
  TEST_ASSERT_NOT_NULL(strstr(result.response.c_str(), "cellular.sim_pin=********"));
  TEST_ASSERT_NULL(strstr(result.response.c_str(), "bt_1234567890abcdef"));
  TEST_ASSERT_NULL(strstr(result.response.c_str(), "secret-password"));
  TEST_ASSERT_NULL(strstr(result.response.c_str(), "cellular-secret"));
}

void test_cli_structured_set_accepts_literal_values() {
  bee_thing::MemoryRuntimeConfigStore store;
  bee_thing::FirmwareConfig defaults = defaultsConfig();
  bee_thing::ConfigCli cli(store, defaults, defaults);

  const bee_thing::ConfigCommandResult result = cli.set("wifi.ssid", "Workshop \"Main\" WiFi");

  TEST_ASSERT_TRUE(result.ok);
  TEST_ASSERT_EQUAL_STRING("Workshop \"Main\" WiFi", cli.config().wifiSsid.c_str());
}

void test_cli_exposes_compiled_modules() {
  bee_thing::MemoryRuntimeConfigStore store;
  bee_thing::FirmwareConfig defaults = defaultsConfig();
  bee_thing::FirmwareConfig current = completeConfig();
  bee_thing::ConfigCli cli(store, defaults, current);

  const bee_thing::ConfigCommandResult sensors = cli.execute("get build.sensors");
  const bee_thing::ConfigCommandResult transports = cli.execute("get build.transports");

  TEST_ASSERT_TRUE(sensors.ok);
  TEST_ASSERT_TRUE(transports.ok);
  TEST_ASSERT_NOT_NULL(strstr(sensors.response.c_str(), "OK build.sensors="));
  TEST_ASSERT_NOT_NULL(strstr(transports.response.c_str(), "OK build.transports="));
}

void test_cli_exposes_config_mode_reason() {
  bee_thing::MemoryRuntimeConfigStore store;
  bee_thing::FirmwareConfig defaults = defaultsConfig();
  bee_thing::FirmwareConfig current = completeConfig();
  bee_thing::ConfigCli cli(store, defaults, current, "config button pressed");

  const bee_thing::ConfigCommandResult result = cli.execute("get config.mode.reason");

  TEST_ASSERT_TRUE(result.ok);
  TEST_ASSERT_EQUAL_STRING("OK config.mode.reason=config button pressed", result.response.c_str());
}

void test_cli_appends_optional_diagnostics_to_show() {
  bee_thing::MemoryRuntimeConfigStore store;
  bee_thing::FirmwareConfig defaults = defaultsConfig();
  bee_thing::FirmwareConfig current = completeConfig();
  bee_thing::ConfigCli cli(
      store,
      defaults,
      current,
      "config button pressed",
      []() { return std::string("battery.charge=83.5\nbattery.voltage=4.012"); }
  );

  const bee_thing::ConfigCommandResult result = cli.execute("show");

  TEST_ASSERT_TRUE(result.ok);
  TEST_ASSERT_NOT_NULL(strstr(result.response.c_str(), "battery.charge=83.5"));
  TEST_ASSERT_NOT_NULL(strstr(result.response.c_str(), "battery.voltage=4.012"));
}

void test_cli_refuses_to_run_with_incomplete_config() {
  bee_thing::MemoryRuntimeConfigStore store;
  bee_thing::FirmwareConfig defaults = defaultsConfig();
  bee_thing::ConfigCli cli(store, defaults, defaults);

  const bee_thing::ConfigCommandResult result = cli.execute("run");

  TEST_ASSERT_FALSE(result.ok);
  TEST_ASSERT_FALSE(result.shouldRun);
  TEST_ASSERT_EQUAL_STRING("ERR ingress.url is required", result.response.c_str());
}

void test_cli_factory_reset_restores_defaults_and_clears_store() {
  bee_thing::MemoryRuntimeConfigStore store;
  bee_thing::FirmwareConfig defaults = defaultsConfig();
  bee_thing::FirmwareConfig current = completeConfig();
  TEST_ASSERT_TRUE(store.save(current));
  bee_thing::ConfigCli cli(store, defaults, current);

  const bee_thing::ConfigCommandResult result = cli.execute("factory-reset");
  const bee_thing::ConfigLoadResult loaded = store.load(defaults);

  TEST_ASSERT_TRUE(result.ok);
  TEST_ASSERT_FALSE(loaded.found);
  TEST_ASSERT_EQUAL_STRING("", cli.config().wifiSsid.c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_cli_sets_validates_and_saves_runtime_config);
  RUN_TEST(test_cli_masks_secrets_when_showing_config);
  RUN_TEST(test_cli_structured_set_accepts_literal_values);
  RUN_TEST(test_cli_exposes_compiled_modules);
  RUN_TEST(test_cli_exposes_config_mode_reason);
  RUN_TEST(test_cli_appends_optional_diagnostics_to_show);
  RUN_TEST(test_cli_refuses_to_run_with_incomplete_config);
  RUN_TEST(test_cli_factory_reset_restores_defaults_and_clears_store);
  return UNITY_END();
}
