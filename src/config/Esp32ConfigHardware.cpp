#include "config/Esp32ConfigHardware.h"

#include <Arduino.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>

namespace bee_thing {

namespace {

[[nodiscard]] bool isConfiguredPin(int pin) {
  return pin >= 0;
}

[[nodiscard]] int activeLevel(bool activeHigh) {
  return activeHigh ? HIGH : LOW;
}

[[nodiscard]] int inactiveLevel(bool activeHigh) {
  return activeHigh ? LOW : HIGH;
}

[[nodiscard]] gpio_num_t toGpioNum(int pin) {
  return static_cast<gpio_num_t>(pin);
}

}  // namespace

Esp32ConfigHardware::Esp32ConfigHardware(Esp32ConfigHardwarePins pins) : pins_(pins) {}

void Esp32ConfigHardware::begin() {
  // Configure only the hardware declared by the selected board preset.
  if (isConfiguredPin(pins_.configButtonPin)) {
    const gpio_num_t configButtonGpio = toGpioNum(pins_.configButtonPin);
    if (rtc_gpio_is_valid_gpio(configButtonGpio)) {
      rtc_gpio_deinit(configButtonGpio);
    }
    pinMode(pins_.configButtonPin, pins_.buttonActiveLow ? INPUT_PULLUP : INPUT_PULLDOWN);
  }
  if (hasRgbLed()) {
    pinMode(pins_.ledRedPin, OUTPUT);
    pinMode(pins_.ledGreenPin, OUTPUT);
    pinMode(pins_.ledBluePin, OUTPUT);
  }
  if (hasRgbLed() || hasWs2812Led()) {
    set(StatusIndicatorState::Off);
  }
}

void Esp32ConfigHardware::enableDeepSleepWakeup() const {
  if (!isConfiguredPin(pins_.configButtonPin)) {
    return;
  }
  const gpio_num_t configButtonGpio = toGpioNum(pins_.configButtonPin);
  if (!rtc_gpio_is_valid_gpio(configButtonGpio)) {
    return;
  }

  rtc_gpio_init(configButtonGpio);
  rtc_gpio_set_direction(configButtonGpio, RTC_GPIO_MODE_INPUT_ONLY);
  if (pins_.buttonActiveLow) {
    rtc_gpio_pullup_en(configButtonGpio);
    rtc_gpio_pulldown_dis(configButtonGpio);
  } else {
    rtc_gpio_pulldown_en(configButtonGpio);
    rtc_gpio_pullup_dis(configButtonGpio);
  }

  const int wakeLevel = pins_.buttonActiveLow ? 0 : 1;
  esp_sleep_enable_ext0_wakeup(configButtonGpio, wakeLevel);
}

bool Esp32ConfigHardware::isConfigRequested() const {
  if (!isConfiguredPin(pins_.configButtonPin)) {
    return false;
  }
  const int pressedLevel = pins_.buttonActiveLow ? LOW : HIGH;
  return digitalRead(pins_.configButtonPin) == pressedLevel;
}

void Esp32ConfigHardware::set(StatusIndicatorState state) {
  // Convert semantic firmware states to low-brightness status colors.
  switch (state) {
    case StatusIndicatorState::Off:
      writeStatusColor(0, 0, 0);
      break;
    case StatusIndicatorState::Normal:
      writeStatusColor(0, 32, 0);
      break;
    case StatusIndicatorState::Config:
      writeStatusColor(0, 0, 32);
      break;
    case StatusIndicatorState::ConfigPortal:
      writeStatusColor(0, 24, 32);
      break;
    case StatusIndicatorState::Warning:
      writeStatusColor(32, 24, 0);
      break;
    case StatusIndicatorState::Error:
      writeStatusColor(32, 0, 0);
      break;
    case StatusIndicatorState::Command:
      writeStatusColor(24, 24, 24);
      break;
  }
}

void Esp32ConfigHardware::animateConfigPortal(std::uint32_t nowMs) {
  constexpr std::uint32_t cycleMs = 1800;
  constexpr std::uint8_t minBlue = 8;
  constexpr std::uint8_t maxBlue = 42;
  const std::uint32_t position = nowMs % cycleMs;
  const std::uint32_t halfCycle = cycleMs / 2;
  const std::uint32_t ramp = position < halfCycle ? position : cycleMs - position;
  const std::uint8_t blue =
      static_cast<std::uint8_t>(minBlue + ((maxBlue - minBlue) * ramp) / halfCycle);
  const std::uint8_t green = static_cast<std::uint8_t>((blue * 3) / 4);
  writeStatusColor(0, green, blue);
}

void Esp32ConfigHardware::writeStatusColor(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const {
  // Drive discrete RGB pins when the board exposes them.
  if (hasRgbLed()) {
    digitalWrite(
        pins_.ledRedPin,
        red > 0 ? activeLevel(pins_.ledActiveHigh) : inactiveLevel(pins_.ledActiveHigh)
    );
    digitalWrite(
        pins_.ledGreenPin,
        green > 0 ? activeLevel(pins_.ledActiveHigh) : inactiveLevel(pins_.ledActiveHigh)
    );
    digitalWrite(
        pins_.ledBluePin,
        blue > 0 ? activeLevel(pins_.ledActiveHigh) : inactiveLevel(pins_.ledActiveHigh)
    );
  }

  // Drive one-pin addressable RGB LEDs, used by ESP32-S3 Super Mini boards.
  if (hasWs2812Led()) {
    neopixelWrite(static_cast<std::uint8_t>(pins_.ws2812LedPin), red, green, blue);
  }
}

bool Esp32ConfigHardware::hasRgbLed() const {
  return isConfiguredPin(pins_.ledRedPin) && isConfiguredPin(pins_.ledGreenPin) && isConfiguredPin(pins_.ledBluePin);
}

bool Esp32ConfigHardware::hasWs2812Led() const {
  return isConfiguredPin(pins_.ws2812LedPin);
}

}  // namespace bee_thing
