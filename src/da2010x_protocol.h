#ifndef DA2010X_SRC_DA2010X_PROTOCOL_H_
#define DA2010X_SRC_DA2010X_PROTOCOL_H_

#include <stdint.h>

namespace da2010x {

/// Six-bit button fields used in the physical IR frame.
enum class Command : uint8_t {
  kPower = 0x01,      ///< Power button.
  kRotation = 0x02,   ///< Rotation button.
  kTempUp = 0x04,     ///< Temperature up button.
  kHeatLevel = 0x08,  ///< Heat Level button.
  kTimer = 0x10,      ///< Timer button.
  kTempDown = 0x20,   ///< Temperature down button.
  kAnimation = 0x3F,  ///< Animation button.
};

constexpr uint16_t kPrefix = 0x36;          ///< Fixed six-bit prefix.
constexpr uint8_t kFrameBits = 12;          ///< Physical frame width in bits.
constexpr uint8_t kCommandBits = 6;         ///< Command field width in bits.
constexpr uint8_t kCarrierKhz = 38;         ///< Assumed default carrier in kHz.
constexpr uint8_t kDefaultFrameCount = 3;   ///< Provisional repeat count.
constexpr uint16_t kLongMarkUs = 1300;      ///< Default one mark, in us.
constexpr uint16_t kShortMarkUs = 450;      ///< Default zero mark, in us.
constexpr uint16_t kShortSpaceUs = 400;     ///< Default one space, in us.
constexpr uint16_t kLongSpaceUs = 1250;     ///< Default zero space, in us.
constexpr uint32_t kFramePeriodUs = 27200;  ///< Default frame period, in us.
constexpr uint8_t kRawTimingCount = 23;  ///< Timings before trailing silence.

constexpr uint8_t kMinCarrierKhz = 30;   ///< Lowest configured carrier.
constexpr uint8_t kMaxCarrierKhz = 60;   ///< Highest configured carrier.
constexpr uint8_t kMaxFrameCount = 8;    ///< Most frames per button press.
constexpr uint16_t kMinTimingUs = 100;   ///< Shortest mark or space.
constexpr uint16_t kMaxTimingUs = 4000;  ///< Longest mark or space.
constexpr uint32_t kMaxFramePeriodUs = 50000;  ///< Longest period, in us.
/// Smallest silence after the longest command, in us. Provisional allowance for
/// backend overhead, which counts against the frame period.
constexpr uint32_t kMinTrailingSilenceUs = 1000;

/// User-adjustable carrier, frame count, and symbol timing.
struct ProtocolConfig {
  uint8_t u8CarrierKhz = kCarrierKhz;          ///< Carrier frequency in kHz.
  uint8_t u8FrameCount = kDefaultFrameCount;   ///< Total frames per press.
  uint16_t u16LongMarkUs = kLongMarkUs;        ///< One mark in us.
  uint16_t u16ShortMarkUs = kShortMarkUs;      ///< Zero mark in us.
  uint16_t u16ShortSpaceUs = kShortSpaceUs;    ///< One space in us.
  uint16_t u16LongSpaceUs = kLongSpaceUs;      ///< Zero space in us.
  uint32_t u32FramePeriodUs = kFramePeriodUs;  ///< Start-to-start period in us.
};

/// One physical frame and the silence needed to complete its period.
struct Waveform {
  /// Alternating marks and spaces.
  uint16_t au16TimingsUs[kRawTimingCount] = {};
  uint32_t u32DurationUs = 0;         ///< Sum of the raw timings.
  uint32_t u32TrailingSilenceUs = 0;  ///< Silence after the final mark.
};

/// Returns true if eCommand is one of the seven supported button fields.
bool IsValidCommand(Command eCommand);

/// Returns the 12-bit physical frame, or zero for an unsupported command.
uint16_t Encode(Command eCommand);

/// Returns true for a total frame count in [1, kMaxFrameCount].
bool IsValidFrameCount(uint8_t u8FrameCount);

/// Returns true if all supported commands fit the configured timing limits.
bool IsValidConfiguration(const ProtocolConfig& stConfig);

/**
 * Generates one MSB-first frame in microseconds.
 *
 * @param eCommand Button field to encode.
 * @param stConfig Valid carrier, repeat count, and frame timings.
 * @param stWaveform Receives the waveform on success. Unchanged on failure.
 * @return True if the command and configuration were valid.
 */
bool GenerateWaveform(Command eCommand, const ProtocolConfig& stConfig,
                      Waveform& stWaveform);

}  // namespace da2010x

#endif  // DA2010X_SRC_DA2010X_PROTOCOL_H_
