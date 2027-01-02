#ifndef DA2010X_TESTS_ESP32_STUBS_ARDUINO_H_
#define DA2010X_TESTS_ESP32_STUBS_ARDUINO_H_

#include <stdint.h>

constexpr uint8_t LOW = 0;
constexpr uint8_t OUTPUT = 1;

uint32_t micros();
void pinMode(uint8_t u8Pin, uint8_t u8Mode);
void digitalWrite(uint8_t u8Pin, uint8_t u8Value);
bool ledcAttach(uint8_t u8Pin, uint32_t u32FrequencyHz, uint8_t u8Resolution);
bool ledcDetach(uint8_t u8Pin);

#endif  // DA2010X_TESTS_ESP32_STUBS_ARDUINO_H_
