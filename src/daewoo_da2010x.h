#ifndef DA2010X_SRC_DAEWOO_DA2010X_H_
#define DA2010X_SRC_DAEWOO_DA2010X_H_

#include <stdint.h>

#include "da2010x_protocol.h"
#include "transmission_backend.h"

namespace da2010x {

/// Result of the controller's most recent mutating operation.
enum class Error : uint8_t {
  kNone,                  ///< The operation succeeded.
  kNotInitialized,        ///< Begin must succeed before sending.
  kInvalidCommand,        ///< The command field is unsupported.
  kInvalidFrameCount,     ///< The requested number of frames is out of range.
  kInvalidConfiguration,  ///< A carrier or timing constraint was violated.
  kBackendFailure,        ///< The backend observed a local failure.
  kTimingOverrun,         ///< The configured frame schedule was missed.
};

/// Blocking, one-way controller for the DA2010X's remote button commands.
class DaewooDA2010X {
 public:
#if defined(ARDUINO)
  /// Uses the shared Arduino-IRremote backend with default configuration.
  DaewooDA2010X();
#endif

  /**
   * Uses an injected backend with default configuration.
   *
   * @param backend Non-owning reference. The backend must outlive this object.
   */
  explicit DaewooDA2010X(TransmissionBackend& backend);

  DaewooDA2010X(const DaewooDA2010X&) = delete;
  DaewooDA2010X& operator=(const DaewooDA2010X&) = delete;

  /**
   * Initializes the transmit pin and leaves it idle.
   *
   * @param tx_pin Output-capable Arduino digital pin number.
   * @return True if initialized. On failure the controller is uninitialized.
   */
  bool Begin(uint8_t tx_pin);

  /**
   * Sends a command using the configured frame count.
   *
   * @param command Supported remote button.
   * @return True if local transmission completed.
   * @see Send(Command, uint8_t)
   */
  bool Send(Command command);

  /**
   * Sends a command with a one-call frame count override.
   *
   * @param command Supported remote button.
   * @param frame_count Total frames, from 1 through kMaxFrameCount.
   * @return True if local transmission completed. Heater reception is unknown.
   *
   * Requires successful Begin. Blocks for about frame_count times the current
   * frame period. A failure can occur after transmission has started.
   */
  bool Send(Command command, uint8_t frame_count);

  /// Sends Power and returns the result of Send(Command).
  bool Power();
  /// Sends Rotation and returns the result of Send(Command).
  bool Rotation();
  /// Sends Temperature Up and returns the result of Send(Command).
  bool TempUp();
  /// Sends Temperature Down and returns the result of Send(Command).
  bool TempDown();
  /// Sends Heat Level and returns the result of Send(Command).
  bool HeatLevel();
  /// Sends Timer and returns the result of Send(Command).
  bool Timer();
  /// Sends Animation and returns the result of Send(Command).
  bool Animation();

  /// Sets the default frame count (1 through kMaxFrameCount). True on success.
  bool SetFrameCount(uint8_t frame_count);
  /// Returns the default number of frames per command.
  uint8_t GetFrameCount() const;

  /// Sets the carrier in kHz (kMinCarrierKhz through kMaxCarrierKhz).
  /// Returns true if the new carrier was accepted.
  bool SetCarrierFrequency(uint8_t carrier_khz);
  /// Returns the configured carrier frequency in kHz.
  uint8_t GetCarrierFrequency() const;

  /// Applies valid settings atomically. Returns true if accepted.
  bool SetConfiguration(const ProtocolConfig& config);
  /// Returns a copy of the active configuration.
  ProtocolConfig GetConfiguration() const;

  /// Returns whether the most recent Begin succeeded.
  bool IsInitialized() const;
  /// Returns the last mutating operation's result. Reads leave it intact.
  Error GetLastError() const;

 private:
  TransmissionBackend& backend_;
  ProtocolConfig config_;
  uint8_t tx_pin_;
  bool initialized_;
  Error last_error_;
};

}  // namespace da2010x

#endif  // DA2010X_SRC_DAEWOO_DA2010X_H_
