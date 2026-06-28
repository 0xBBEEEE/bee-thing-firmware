#include <unity.h>

#include "bee_thing/core/MessageId.h"

void test_build_message_id_is_stable_and_padded() {
  const std::string messageId = bee_thing::buildMessageId("esp32dev", 12, 3);

  TEST_ASSERT_EQUAL_STRING("esp32dev-00000012-00000003", messageId.c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_build_message_id_is_stable_and_padded);
  return UNITY_END();
}
