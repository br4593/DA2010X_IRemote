#ifndef DA2010X_SRC_TRANSMISSION_BACKEND_H_
#define DA2010X_SRC_TRANSMISSION_BACKEND_H_

#include <stdint.h>

#include "da2010x_protocol.h"

namespace da2010x {

/// Result reported by the local transmission scheduler.
enum class TransmissionResult : uint8_t {
  kCompleted,       ///< All requested frame periods completed.
  kBackendFailure,  ///< The backend reported a frame operation failure.
  kTimingOverrun,   ///< Timing exceeded a scheduled frame period.
};

/// Low-level interface for synchronous transmission.
class TransmissionBackend {
 public:
  /// Maximum tolerated lateness when starting a repeat, in us.
  static constexpr uint32_t kMaxWaitLatenessUs = 100;

  /// Configures an output pin without sending. Returns false on local failure.
  virtual bool Initialize(uint8_t u8TxPin) = 0;

  /**
   * Sends complete frames and waits through the final frame period.
   *
   * Requires a successfully initialized pin, a generated waveform, a valid
   * carrier frequency in kHz, and a frame count from 1 through kMaxFrameCount.
   * Blocks for approximately u8FrameCount times the configured frame period.
   * Late completion of the final silence is accepted because no repeat follows.
   * An error can occur after one or more frames have gone out.
   */
  TransmissionResult SendFrames(uint8_t u8TxPin, const Waveform& stWaveform,
                                uint8_t u8CarrierKhz, uint8_t u8FrameCount);

 protected:
  ~TransmissionBackend() = default;

  /// Returns an unsigned microsecond clock that may wrap at 2^32.
  virtual uint32_t GetTimeUs() = 0;

  /// Waits until at least u32DurationUs have elapsed since u32StartUs.
  virtual void WaitUntil(uint32_t u32StartUs, uint32_t u32DurationUs) = 0;

  /// Sends the raw timings synchronously. Reports observable local failures.
  virtual bool SendFrame(uint8_t u8TxPin, const Waveform& stWaveform,
                         uint8_t u8CarrierKhz) = 0;
};

}  // namespace da2010x

#endif  // DA2010X_SRC_TRANSMISSION_BACKEND_H_
