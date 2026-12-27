#include "transmission_backend.h"

#include <stdint.h>

#include "da2010x_protocol.h"

namespace da2010x {

constexpr uint32_t TransmissionBackend::kMaxWaitLatenessUs;

TransmissionResult TransmissionBackend::SendFrames(uint8_t tx_pin,
                                                   const Waveform& waveform,
                                                   uint8_t carrier_khz,
                                                   uint8_t frame_count) {
  const uint32_t period_us =
      waveform.duration_us + waveform.trailing_silence_us;
  uint32_t start_us = GetTimeUs();

  for (uint8_t frame = 0; frame < frame_count; ++frame) {
    if (!SendFrame(tx_pin, waveform, carrier_khz)) {
      return TransmissionResult::kBackendFailure;
    }

    const uint32_t elapsed_us = GetTimeUs() - start_us;
    if (elapsed_us > period_us) {
      return TransmissionResult::kTimingOverrun;
    }

    // Waiting against the frame start includes time spent inside SendFrame.
    WaitUntil(start_us, period_us);
    if (frame + 1 == frame_count) {
      // Lateness here only lengthens the silence after a complete command.
      break;
    }

    const uint32_t wake_us = GetTimeUs();
    if (wake_us - start_us > period_us + kMaxWaitLatenessUs) {
      return TransmissionResult::kTimingOverrun;
    }

    // Base the next period on the actual wake time to avoid compressing a gap.
    start_us = wake_us;
  }

  return TransmissionResult::kCompleted;
}

}  // namespace da2010x
