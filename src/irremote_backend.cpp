#include "irremote_backend.h"

#if defined(ARDUINO)

#include <Arduino.h>
#include <stdint.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <driver/gpio.h>
#include <esp_arduino_version.h>
#endif

// Keep Arduino-IRremote's implementation in a single translation unit.
#define NO_LED_SEND_FEEDBACK_CODE
#include <IRremote.hpp>

#include "da2010x_protocol.h"
#include "transmission_backend.h"

namespace da2010x {
namespace {

class IrremoteBackend : public TransmissionBackend {
 public:
  bool Initialize(uint8_t u8TxPin) override {
#if defined(ARDUINO_ARCH_ESP32)
    if (u8TxPin >= SOC_GPIO_PIN_COUNT || !GPIO_IS_VALID_OUTPUT_GPIO(u8TxPin)) {
      return false;
    }
#else
    if (u8TxPin >= NUM_DIGITAL_PINS || digitalPinToPort(u8TxPin) == NOT_A_PIN) {
      return false;
    }
    digitalWrite(u8TxPin, LOW);
#endif

    pinMode(u8TxPin, OUTPUT);
    digitalWrite(u8TxPin, LOW);
    IrSender.begin(u8TxPin, DISABLE_LED_FEEDBACK, USE_DEFAULT_FEEDBACK_LED_PIN);
    return true;
  }

 protected:
  uint32_t GetTimeUs() override { return static_cast<uint32_t>(micros()); }

  void WaitUntil(uint32_t u32StartUs, uint32_t u32DurationUs) override {
    while (GetTimeUs() - u32StartUs < u32DurationUs) {
      // Poll the clock to avoid delay granularity and 16-bit delay limits.
    }
  }

  bool SendFrame(uint8_t u8TxPin, const Waveform& stWaveform,
                 uint8_t u8CarrierKhz) override {
    IrSender.setSendPin(u8TxPin);
#if defined(ARDUINO_ARCH_ESP32) && defined(SEND_PWM_BY_TIMER)
    // IRremote's mark uses an 8-bit LEDC channel. Own its attachment here
    // because IRremote can cache the pin and carrier across raw sends.
    constexpr uint8_t kCarrierResolutionBits = 8;
    const uint32_t u32CarrierHz = static_cast<uint32_t>(u8CarrierKhz) * 1000U;
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
    if (!ledcAttach(u8TxPin, u32CarrierHz, kCarrierResolutionBits)) {
      return false;
    }
#else
    if (ledcSetup(SEND_LEDC_CHANNEL, u32CarrierHz, kCarrierResolutionBits) ==
        0) {
      return false;
    }
    ledcAttachPin(u8TxPin, SEND_LEDC_CHANNEL);
#endif
    for (uint8_t u8Index = 0; u8Index < kRawTimingCount; ++u8Index) {
      if (u8Index % 2 == 0) {
        IrSender.mark(stWaveform.au16TimingsUs[u8Index]);
      } else {
        IrSender.space(stWaveform.au16TimingsUs[u8Index]);
      }
    }
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
    const bool bReleased = ledcDetach(u8TxPin);
#else
    ledcDetachPin(u8TxPin);
    const bool bReleased = true;
#endif
    pinMode(u8TxPin, OUTPUT);
    digitalWrite(u8TxPin, LOW);
    return bReleased;
#else
    IrSender.sendRaw(stWaveform.au16TimingsUs, kRawTimingCount, u8CarrierKhz);
    return true;
#endif
  }
};

}  // namespace

TransmissionBackend& GetIrremoteBackend() {
  static IrremoteBackend s_objBackend;
  return s_objBackend;
}

}  // namespace da2010x

#endif  // defined(ARDUINO)
