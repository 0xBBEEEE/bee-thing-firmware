#include <unity.h>

#include "bee_thing/core/Reading.h"
#include "bee_thing/protocol/BeeThingJsonPayload.h"

void test_http_payload_matches_bee_thing_ingress_contract() {
  bee_thing::ReadingSet readings;
  readings.weightKg = 42.5;
  readings.temperatureC = 18.25;
  readings.humidityPct = 65.0;
  readings.batteryVoltageV = 4.123;

  const bee_thing::MeasurementEnvelope envelope{
      "1",
      "esp32-000001",
      bee_thing::DeviceInfo{"bee-thing-fw/0.1.0", "esp32dev_wifi_hx711", "wifi"},
      readings,
  };

  const std::string payload = bee_thing::buildBeeThingJsonPayload(envelope);

  TEST_ASSERT_NOT_EQUAL(std::string::npos, payload.find("\"schema_version\":\"1\""));
  TEST_ASSERT_NOT_EQUAL(std::string::npos, payload.find("\"message_id\":\"esp32-000001\""));
  TEST_ASSERT_NOT_EQUAL(std::string::npos, payload.find("\"firmware\":\"bee-thing-fw/0.1.0\""));
  TEST_ASSERT_NOT_EQUAL(std::string::npos, payload.find("\"hardware\":\"esp32dev_wifi_hx711\""));
  TEST_ASSERT_NOT_EQUAL(std::string::npos, payload.find("\"network\":{\"type\":\"wifi\"}"));
  TEST_ASSERT_NOT_EQUAL(std::string::npos, payload.find("\"weight_kg\":42.5"));
  TEST_ASSERT_NOT_EQUAL(std::string::npos, payload.find("\"temperature_c\":18.25"));
  TEST_ASSERT_NOT_EQUAL(std::string::npos, payload.find("\"humidity_pct\":65"));
  TEST_ASSERT_NOT_EQUAL(std::string::npos, payload.find("\"battery_voltage_v\":4.123"));
  TEST_ASSERT_EQUAL(std::string::npos, payload.find("\"battery_pct\""));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_http_payload_matches_bee_thing_ingress_contract);
  return UNITY_END();
}
