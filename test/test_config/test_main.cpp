#include <unity.h>

#include "bee_thing/core/Config.h"
#include "bee_thing/core/ConfigStore.h"

namespace {

bee_thing::FirmwareConfig validConfig() {
  return bee_thing::FirmwareConfig{
      "fw",
      "profile",
      "https://example.test/metrics",
      "scale-token",
      "wifi",
      "password",
      "internet",
      "",
      "",
      "",
      1234.0,
      42.0,
      900,
      bee_thing::FIRMWARE_CONFIG_SCHEMA_VERSION,
  };
}

}  // namespace

void test_valid_config_passes_validation() {
  const bee_thing::FirmwareConfig config = validConfig();
  const bee_thing::FirmwareConfigValidationResult result = bee_thing::validateFirmwareConfig(config);

  TEST_ASSERT_TRUE(result.ok);
  TEST_ASSERT_EQUAL_STRING("", result.error.c_str());
}

void test_missing_required_secret_fails_validation() {
  bee_thing::FirmwareConfig config = validConfig();
  config.scaleToken = "";

  const bee_thing::FirmwareConfigValidationResult result = bee_thing::validateFirmwareConfig(config);

  TEST_ASSERT_FALSE(result.ok);
  TEST_ASSERT_EQUAL_STRING("scale.token is required", result.error.c_str());
}

void test_zero_scale_factor_fails_validation() {
  bee_thing::FirmwareConfig config = validConfig();
  config.hx711ScaleFactor = 0.0;

  const bee_thing::FirmwareConfigValidationResult result = bee_thing::validateFirmwareConfig(config);

  TEST_ASSERT_FALSE(result.ok);
  TEST_ASSERT_EQUAL_STRING("hx711.scale_factor must be a non-zero finite number", result.error.c_str());
}

void test_memory_store_preserves_runtime_values_and_uses_build_defaults_for_identity() {
  bee_thing::MemoryRuntimeConfigStore store;
  bee_thing::FirmwareConfig defaults = validConfig();
  bee_thing::FirmwareConfig saved = validConfig();
  saved.firmwareVersion = "old-fw";
  saved.hardwareProfile = "old-profile";
  saved.wifiSsid = "field-wifi";

  TEST_ASSERT_TRUE(store.save(saved));
  const bee_thing::ConfigLoadResult result = store.load(defaults);

  TEST_ASSERT_TRUE(result.ok);
  TEST_ASSERT_TRUE(result.found);
  TEST_ASSERT_EQUAL_STRING("fw", result.config.firmwareVersion.c_str());
  TEST_ASSERT_EQUAL_STRING("profile", result.config.hardwareProfile.c_str());
  TEST_ASSERT_EQUAL_STRING("field-wifi", result.config.wifiSsid.c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_valid_config_passes_validation);
  RUN_TEST(test_missing_required_secret_fails_validation);
  RUN_TEST(test_zero_scale_factor_fails_validation);
  RUN_TEST(test_memory_store_preserves_runtime_values_and_uses_build_defaults_for_identity);
  return UNITY_END();
}
