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
  virtual bool Initialize(uint8_t tx_pin) = 0;

  /**
   * Sends complete frames and waits through the final frame period.
   *
   * Requires a successfully initialized pin, a generated waveform, a valid
   * carrier frequency in kHz, and a frame count from 1 through kMaxFrameCount.
   * Blocks for approximately frame_count times the configured frame period.
   * Late completion of the final silence is accepted because no repeat follows.
   * An error can occur after one or more frames have gone out.
   */
  TransmissionResult SendFrames(uint8_t tx_pin, const Waveform& waveform,
                                uint8_t carrier_khz, uint8_t frame_count);

 protected:
  ~TransmissionBackend() = default;

  /// Returns an unsigned microsecond clock that may wrap at 2^32.
  virtual uint32_t GetTimeUs() = 0;

  /// Waits until at least duration_us have elapsed since start_us.
  virtual void WaitUntil(uint32_t start_us, uint32_t duration_us) = 0;

  /// Sends the raw timings synchronously. Reports observable local failures.
  virtual bool SendFrame(uint8_t tx_pin, const Waveform& waveform,
                         uint8_t carrier_khz) = 0;
};

}  // namespace da2010x

#endif  // DA2010X_SRC_TRANSMISSION_BACKEND_H_
