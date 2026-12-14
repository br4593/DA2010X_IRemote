#ifndef DA2010X_TESTS_FAKE_TRANSMISSION_BACKEND_H_
#define DA2010X_TESTS_FAKE_TRANSMISSION_BACKEND_H_

#include <stdint.h>

#include <vector>

#include "da2010x_protocol.h"
#include "transmission_backend.h"

namespace da2010x {

struct FakeTransmissionBackend : public TransmissionBackend {
  struct Frame {
    uint8_t tx_pin;
    uint8_t carrier_khz;
    uint32_t start_us;
    Waveform waveform;
  };

  bool Initialize(uint8_t tx_pin) override {
    initialized_pins.push_back(tx_pin);
    return initialize_success;
  }

  bool initialize_success = true;
  bool send_success = true;
  uint32_t now_us = 0;
  uint32_t send_overhead_us = 0;
  uint32_t wait_lateness_us = 0;
  std::vector<uint8_t> initialized_pins;
  std::vector<Frame> frames;

 protected:
  uint32_t GetTimeUs() override { return now_us; }

  void WaitUntil(uint32_t start_us, uint32_t duration_us) override {
    now_us = start_us + duration_us + wait_lateness_us;
  }

  bool SendFrame(uint8_t tx_pin, const Waveform& waveform,
                 uint8_t carrier_khz) override {
    if (!send_success) {
      return false;
    }
    frames.push_back({tx_pin, carrier_khz, now_us, waveform});
    now_us += waveform.duration_us + send_overhead_us;
    return true;
  }
};

}  // namespace da2010x

#endif  // DA2010X_TESTS_FAKE_TRANSMISSION_BACKEND_H_
