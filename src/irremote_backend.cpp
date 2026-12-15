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
  bool Initialize(uint8_t tx_pin) override {
#if defined(ARDUINO_ARCH_ESP32)
    if (tx_pin >= SOC_GPIO_PIN_COUNT || !GPIO_IS_VALID_OUTPUT_GPIO(tx_pin)) {
      return false;
    }
#else
    if (tx_pin >= NUM_DIGITAL_PINS || digitalPinToPort(tx_pin) == NOT_A_PIN) {
      return false;
    }
    digitalWrite(tx_pin, LOW);
#endif

    pinMode(tx_pin, OUTPUT);
    digitalWrite(tx_pin, LOW);
    IrSender.begin(tx_pin, DISABLE_LED_FEEDBACK, USE_DEFAULT_FEEDBACK_LED_PIN);
    return true;
  }

 protected:
  uint32_t GetTimeUs() override { return static_cast<uint32_t>(micros()); }

  void WaitUntil(uint32_t start_us, uint32_t duration_us) override {
    while (GetTimeUs() - start_us < duration_us) {
      // Poll the clock to avoid delay granularity and 16-bit delay limits.
    }
  }

  bool SendFrame(uint8_t tx_pin, const Waveform& waveform,
                 uint8_t carrier_khz) override {
    IrSender.setSendPin(tx_pin);
#if defined(ARDUINO_ARCH_ESP32) && defined(SEND_PWM_BY_TIMER)
    // IRremote's mark uses an 8-bit LEDC channel. Own its attachment here
    // because IRremote can cache the pin and carrier across raw sends.
    constexpr uint8_t kCarrierResolutionBits = 8;
    const uint32_t carrier_hz = static_cast<uint32_t>(carrier_khz) * 1000U;
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
    if (!ledcAttach(tx_pin, carrier_hz, kCarrierResolutionBits)) {
      return false;
    }
#else
    if (ledcSetup(SEND_LEDC_CHANNEL, carrier_hz, kCarrierResolutionBits) == 0) {
      return false;
    }
    ledcAttachPin(tx_pin, SEND_LEDC_CHANNEL);
#endif
    for (uint8_t index = 0; index < kRawTimingCount; ++index) {
      if (index % 2 == 0) {
        IrSender.mark(waveform.timings_us[index]);
      } else {
        IrSender.space(waveform.timings_us[index]);
      }
    }
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
    const bool released = ledcDetach(tx_pin);
#else
    ledcDetachPin(tx_pin);
    const bool released = true;
#endif
    pinMode(tx_pin, OUTPUT);
    digitalWrite(tx_pin, LOW);
    return released;
#else
    IrSender.sendRaw(waveform.timings_us, kRawTimingCount, carrier_khz);
    return true;
#endif
  }
};

}  // namespace

TransmissionBackend& GetIrremoteBackend() {
  static IrremoteBackend backend;
  return backend;
}

}  // namespace da2010x

#endif  // defined(ARDUINO)
