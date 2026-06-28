#include <unity.h>

#include "bee_thing/core/Calibration.h"

void test_raw_value_is_converted_with_tare_and_scale_factor() {
  const bee_thing::LinearCalibration calibration(1000.0, 2000.0);

  TEST_ASSERT_FLOAT_WITHIN(0.001F, 3.0F, static_cast<float>(calibration.rawToUnits(5000.0)));
}

void test_zero_scale_factor_returns_zero() {
  const bee_thing::LinearCalibration calibration(0.0, 2000.0);

  TEST_ASSERT_FLOAT_WITHIN(0.001F, 0.0F, static_cast<float>(calibration.rawToUnits(5000.0)));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_raw_value_is_converted_with_tare_and_scale_factor);
  RUN_TEST(test_zero_scale_factor_returns_zero);
  return UNITY_END();
}
