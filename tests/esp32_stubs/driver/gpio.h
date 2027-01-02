#ifndef DA2010X_TESTS_ESP32_STUBS_DRIVER_GPIO_H_
#define DA2010X_TESTS_ESP32_STUBS_DRIVER_GPIO_H_

#include <stdint.h>

constexpr uint8_t SOC_GPIO_PIN_COUNT = 40;
constexpr bool GPIO_IS_VALID_OUTPUT_GPIO(uint8_t u8Pin) { return u8Pin < 34; }

#endif  // DA2010X_TESTS_ESP32_STUBS_DRIVER_GPIO_H_
