#ifndef DA2010X_TESTS_ESP32_STUBS_IRREMOTE_HPP_
#define DA2010X_TESTS_ESP32_STUBS_IRREMOTE_HPP_

#include <stdint.h>

#define SEND_PWM_BY_TIMER
constexpr bool DISABLE_LED_FEEDBACK = false;
constexpr uint8_t USE_DEFAULT_FEEDBACK_LED_PIN = 0;

class MockIrSender {
 public:
  void begin(uint8_t u8Pin, bool bFeedback, uint8_t u8FeedbackPin);
  void setSendPin(uint8_t u8Pin);
  void sendRaw(const uint16_t* pu16TimingsUs, uint8_t u8Count,
               uint8_t u8CarrierKhz);
  void mark(uint16_t u16DurationUs);
  void space(uint16_t u16DurationUs);

 private:
  uint8_t m_u8Pin = 0;
  uint8_t m_u8LastPin = 0;
  uint8_t m_u8LastCarrierKhz = 0;
};

extern MockIrSender IrSender;

#endif  // DA2010X_TESTS_ESP32_STUBS_IRREMOTE_HPP_
