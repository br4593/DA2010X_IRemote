#ifndef DA2010X_TESTS_ESP32_STUBS_IRREMOTE_HPP_
#define DA2010X_TESTS_ESP32_STUBS_IRREMOTE_HPP_

#include <stdint.h>

#define SEND_PWM_BY_TIMER
constexpr bool DISABLE_LED_FEEDBACK = false;
constexpr uint8_t USE_DEFAULT_FEEDBACK_LED_PIN = 0;

class MockIrSender {
 public:
  void begin(uint8_t pin, bool feedback, uint8_t feedback_pin);
  void setSendPin(uint8_t pin);
  void sendRaw(const uint16_t* timings_us, uint8_t count, uint8_t carrier_khz);
  void mark(uint16_t duration_us);
  void space(uint16_t duration_us);

 private:
  uint8_t pin_ = 0;
  uint8_t last_pin_ = 0;
  uint8_t last_carrier_khz_ = 0;
};

extern MockIrSender IrSender;

#endif  // DA2010X_TESTS_ESP32_STUBS_IRREMOTE_HPP_
