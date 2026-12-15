#ifndef DA2010X_TESTS_ESP32_STUBS_ARDUINO_H_
#define DA2010X_TESTS_ESP32_STUBS_ARDUINO_H_

#include <stdint.h>

constexpr uint8_t LOW = 0;
constexpr uint8_t OUTPUT = 1;

uint32_t micros();
void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t value);
bool ledcAttach(uint8_t pin, uint32_t frequency_hz, uint8_t resolution);
bool ledcDetach(uint8_t pin);

#endif  // DA2010X_TESTS_ESP32_STUBS_ARDUINO_H_
