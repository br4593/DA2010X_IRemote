#include "transmission_backend.h"

#include <stdint.h>

#include "da2010x_protocol.h"

namespace da2010x {

constexpr uint32_t TransmissionBackend::kMaxWaitLatenessUs;

TransmissionResult TransmissionBackend::SendFrames(uint8_t u8TxPin,
                                                   const Waveform& stWaveform,
                                                   uint8_t u8CarrierKhz,
                                                   uint8_t u8FrameCount) {
  const uint32_t u32PeriodUs =
      stWaveform.u32DurationUs + stWaveform.u32TrailingSilenceUs;
  uint32_t u32StartUs = GetTimeUs();

  for (uint8_t u8Frame = 0; u8Frame < u8FrameCount; ++u8Frame) {
    if (!SendFrame(u8TxPin, stWaveform, u8CarrierKhz)) {
      return TransmissionResult::kBackendFailure;
    }

    const uint32_t u32ElapsedUs = GetTimeUs() - u32StartUs;
    if (u32ElapsedUs > u32PeriodUs) {
      return TransmissionResult::kTimingOverrun;
    }

    // Waiting against the frame start includes time spent inside SendFrame.
    WaitUntil(u32StartUs, u32PeriodUs);
    if (u8Frame + 1 == u8FrameCount) {
      // Lateness here only lengthens the silence after a complete command.
      break;
    }

    const uint32_t u32WakeUs = GetTimeUs();
    if (u32WakeUs - u32StartUs > u32PeriodUs + kMaxWaitLatenessUs) {
      return TransmissionResult::kTimingOverrun;
    }

    // Base the next period on the actual wake time to avoid compressing a gap.
    u32StartUs = u32WakeUs;
  }

  return TransmissionResult::kCompleted;
}

}  // namespace da2010x
