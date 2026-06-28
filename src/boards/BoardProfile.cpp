#include "boards/BoardProfile.h"

#ifndef BEE_CONFIG_BUTTON_PIN
#define BEE_CONFIG_BUTTON_PIN -1
#endif

#ifndef BEE_CONFIG_BUTTON_ACTIVE_LOW
#define BEE_CONFIG_BUTTON_ACTIVE_LOW 1
#endif

#ifndef BEE_STATUS_LED_RED_PIN
#define BEE_STATUS_LED_RED_PIN -1
#endif

#ifndef BEE_STATUS_LED_GREEN_PIN
#define BEE_STATUS_LED_GREEN_PIN -1
#endif

#ifndef BEE_STATUS_LED_BLUE_PIN
#define BEE_STATUS_LED_BLUE_PIN -1
#endif

#ifndef BEE_STATUS_LED_WS2812_PIN
#define BEE_STATUS_LED_WS2812_PIN -1
#endif

#ifndef BEE_STATUS_LED_ACTIVE_HIGH
#define BEE_STATUS_LED_ACTIVE_HIGH 1
#endif

namespace bee_thing {

BoardProfile buildBoardProfile() {
  return BoardProfile{
      Esp32ConfigHardwarePins{
          BEE_CONFIG_BUTTON_PIN,
          BEE_STATUS_LED_RED_PIN,
          BEE_STATUS_LED_GREEN_PIN,
          BEE_STATUS_LED_BLUE_PIN,
          BEE_STATUS_LED_WS2812_PIN,
          BEE_CONFIG_BUTTON_ACTIVE_LOW != 0,
          BEE_STATUS_LED_ACTIVE_HIGH != 0,
      },
  };
}

}  // namespace bee_thing
