#include "da2010x_protocol.h"

#include <stdint.h>

namespace da2010x {
namespace {

constexpr Command kCommands[] = {
    Command::kPower,     Command::kRotation, Command::kTempUp,
    Command::kHeatLevel, Command::kTimer,    Command::kTempDown,
    Command::kAnimation,
};

bool IsValidTiming(uint16_t duration_us) {
  return duration_us >= kMinTimingUs && duration_us <= kMaxTimingUs;
}

Waveform BuildWaveform(uint16_t frame, const ProtocolConfig& config) {
  Waveform waveform;
  uint8_t timing_index = 0;

  for (uint16_t mask = 1U << (kFrameBits - 1); mask != 0; mask >>= 1) {
    const bool one = (frame & mask) != 0;
    const uint16_t mark_us = one ? config.long_mark_us : config.short_mark_us;
    waveform.timings_us[timing_index++] = mark_us;
    waveform.duration_us += mark_us;
    if (mask != 1) {
      const uint16_t space_us =
          one ? config.short_space_us : config.long_space_us;
      waveform.timings_us[timing_index++] = space_us;
      waveform.duration_us += space_us;
    }
  }

  return waveform;
}

uint32_t GetDurationUs(uint16_t frame, const ProtocolConfig& config) {
  const uint32_t one_symbol_us =
      static_cast<uint32_t>(config.long_mark_us) + config.short_space_us;
  const uint32_t zero_symbol_us =
      static_cast<uint32_t>(config.short_mark_us) + config.long_space_us;
  uint32_t duration_us =
      (frame & 1U) != 0 ? config.long_mark_us : config.short_mark_us;
  for (frame >>= 1; frame != 0; frame >>= 1) {
    duration_us += (frame & 1U) != 0 ? one_symbol_us : zero_symbol_us;
  }
  // All supported frames have the same leading one at bit 11.
  return duration_us;
}

}  // namespace

bool IsValidCommand(Command command) {
  for (Command supported : kCommands) {
    if (command == supported) {
      return true;
    }
  }
  return false;
}

uint16_t Encode(Command command) {
  if (!IsValidCommand(command)) {
    return 0;
  }
  return (kPrefix << kCommandBits) | static_cast<uint8_t>(command);
}

bool IsValidFrameCount(uint8_t frame_count) {
  return frame_count != 0 && frame_count <= kMaxFrameCount;
}

bool IsValidConfiguration(const ProtocolConfig& config) {
  if (!IsValidFrameCount(config.frame_count) ||
      config.carrier_khz < kMinCarrierKhz ||
      config.carrier_khz > kMaxCarrierKhz ||
      !IsValidTiming(config.long_mark_us) ||
      !IsValidTiming(config.short_mark_us) ||
      !IsValidTiming(config.short_space_us) ||
      !IsValidTiming(config.long_space_us) ||
      config.long_mark_us <= config.short_mark_us ||
      config.long_space_us <= config.short_space_us ||
      config.frame_period_us > kMaxFramePeriodUs) {
    return false;
  }

  // Backend overhead must fit in the gap even for the longest command.
  for (Command command : kCommands) {
    if (config.frame_period_us <
        GetDurationUs(Encode(command), config) + kMinTrailingSilenceUs) {
      return false;
    }
  }
  return true;
}

bool GenerateWaveform(Command command, const ProtocolConfig& config,
                      Waveform& waveform) {
  const uint16_t frame = Encode(command);
  if (frame == 0 || !IsValidConfiguration(config)) {
    return false;
  }

  waveform = BuildWaveform(frame, config);
  waveform.trailing_silence_us = config.frame_period_us - waveform.duration_us;
  return true;
}

}  // namespace da2010x
