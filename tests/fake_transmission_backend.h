#ifndef DA2010X_TESTS_FAKE_TRANSMISSION_BACKEND_H_
#define DA2010X_TESTS_FAKE_TRANSMISSION_BACKEND_H_

#include <stdint.h>

#include <vector>

#include "da2010x_protocol.h"
#include "transmission_backend.h"

namespace da2010x {

struct FakeTransmissionBackend : public TransmissionBackend {
  struct Frame {
    uint8_t u8TxPin;
    uint8_t u8CarrierKhz;
    uint32_t u32StartUs;
    Waveform stWaveform;
  };

  bool Initialize(uint8_t u8TxPin) override {
    vecInitializedPins.push_back(u8TxPin);
    return bInitializeSuccess;
  }

  bool bInitializeSuccess = true;
  bool bSendSuccess = true;
  uint32_t u32NowUs = 0;
  uint32_t u32SendOverheadUs = 0;
  uint32_t u32WaitLatenessUs = 0;
  std::vector<uint8_t> vecInitializedPins;
  std::vector<Frame> vecFrames;

 protected:
  uint32_t GetTimeUs() override { return u32NowUs; }

  void WaitUntil(uint32_t u32StartUs, uint32_t u32DurationUs) override {
    u32NowUs = u32StartUs + u32DurationUs + u32WaitLatenessUs;
  }

  bool SendFrame(uint8_t u8TxPin, const Waveform& stWaveform,
                 uint8_t u8CarrierKhz) override {
    if (!bSendSuccess) {
      return false;
    }
    vecFrames.push_back({u8TxPin, u8CarrierKhz, u32NowUs, stWaveform});
    u32NowUs += stWaveform.u32DurationUs + u32SendOverheadUs;
    return true;
  }
};

}  // namespace da2010x

#endif  // DA2010X_TESTS_FAKE_TRANSMISSION_BACKEND_H_
