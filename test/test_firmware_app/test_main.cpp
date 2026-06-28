#include <unity.h>

#include "bee_thing/core/FirmwareApp.h"

namespace {

class FakeSensor final : public bee_thing::Sensor {
 public:
  [[nodiscard]] const char* name() const override {
    return "fake";
  }

  [[nodiscard]] bool begin() override {
    return true;
  }

  [[nodiscard]] bee_thing::SensorResult read() override {
    bee_thing::ReadingSet readings;
    readings.weightKg = 12.0;
    return bee_thing::SensorResult::success(readings);
  }
};

class FakeTransport final : public bee_thing::Transport {
 public:
  [[nodiscard]] const char* name() const override {
    return "fake";
  }

  [[nodiscard]] bool begin() override {
    return true;
  }

  [[nodiscard]] bee_thing::TransportResult send(const bee_thing::MeasurementEnvelope& envelope) override {
    sent = true;
    lastEnvelope = envelope;
    return bee_thing::TransportResult::delivered(202);
  }

  bool sent = false;
  bee_thing::MeasurementEnvelope lastEnvelope;
};

}  // namespace

void test_app_reads_sensors_and_sends_through_transport() {
  FakeSensor sensor;
  FakeTransport transport;
  bee_thing::Sensor* sensors[] = {&sensor};
  bee_thing::DeviceInfo device{"fw", "profile", "wifi"};
  bee_thing::FirmwareApp app(sensors, 1, transport, device, "profile", 7);

  TEST_ASSERT_TRUE(app.begin());
  const bee_thing::FirmwareRunResult result = app.runOnce();

  TEST_ASSERT_TRUE(result.ok);
  TEST_ASSERT_TRUE(transport.sent);
  TEST_ASSERT_EQUAL_STRING("profile-00000007-00000001", transport.lastEnvelope.messageId.c_str());
  TEST_ASSERT_TRUE(transport.lastEnvelope.readings.weightKg.has_value());
  TEST_ASSERT_FLOAT_WITHIN(0.001F, 12.0F, static_cast<float>(*transport.lastEnvelope.readings.weightKg));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_app_reads_sensors_and_sends_through_transport);
  return UNITY_END();
}
