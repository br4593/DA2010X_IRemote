#include "irremote_backend.h"

#if defined(ARDUINO)

#include <Arduino.h>
#include <stdint.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <driver/gpio.h>
#include <esp_arduino_version.h>
#endif

// Keep Arduino-IRremote's implementation in a single translation unit.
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
    IrSender.sendRaw(waveform.timings_us, kRawTimingCount, carrier_khz);
    bool completed = true;
#if defined(ARDUINO_ARCH_ESP32) && defined(SEND_PWM_BY_TIMER)
    // Release the LEDC route so the next frame can change pin or carrier.
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
    completed = ledcDetach(tx_pin);
#else
    ledcDetachPin(tx_pin);
#endif
    pinMode(tx_pin, OUTPUT);
    digitalWrite(tx_pin, LOW);
#endif
    return completed;
  }
};

}  // namespace

TransmissionBackend& GetIrremoteBackend() {
  static IrremoteBackend backend;
  return backend;
}

}  // namespace da2010x

#endif  // defined(ARDUINO)
