#include "da2010x_protocol.h"

#include <stdint.h>

namespace da2010x {
namespace {

constexpr Command kCommands[] = {
    Command::kPower,     Command::kRotation, Command::kTempUp,
    Command::kHeatLevel, Command::kTimer,    Command::kTempDown,
    Command::kAnimation,
};

bool IsValidTiming(uint16_t u16DurationUs) {
  return u16DurationUs >= kMinTimingUs && u16DurationUs <= kMaxTimingUs;
}

Waveform BuildWaveform(uint16_t u16Frame, const ProtocolConfig& stConfig) {
  Waveform stWaveform;
  uint8_t u8TimingIndex = 0;

  for (uint16_t u16Mask = 1U << (kFrameBits - 1); u16Mask != 0; u16Mask >>= 1) {
    const bool bOne = (u16Frame & u16Mask) != 0;
    const uint16_t u16MarkUs =
        bOne ? stConfig.u16LongMarkUs : stConfig.u16ShortMarkUs;
    stWaveform.au16TimingsUs[u8TimingIndex++] = u16MarkUs;
    stWaveform.u32DurationUs += u16MarkUs;
    if (u16Mask != 1) {
      const uint16_t u16SpaceUs =
          bOne ? stConfig.u16ShortSpaceUs : stConfig.u16LongSpaceUs;
      stWaveform.au16TimingsUs[u8TimingIndex++] = u16SpaceUs;
      stWaveform.u32DurationUs += u16SpaceUs;
    }
  }

  return stWaveform;
}

uint32_t GetDurationUs(uint16_t u16Frame, const ProtocolConfig& stConfig) {
  const uint32_t u32OneSymbolUs =
      static_cast<uint32_t>(stConfig.u16LongMarkUs) + stConfig.u16ShortSpaceUs;
  const uint32_t u32ZeroSymbolUs =
      static_cast<uint32_t>(stConfig.u16ShortMarkUs) + stConfig.u16LongSpaceUs;
  uint32_t u32DurationUs =
      (u16Frame & 1U) != 0 ? stConfig.u16LongMarkUs : stConfig.u16ShortMarkUs;
  for (u16Frame >>= 1; u16Frame != 0; u16Frame >>= 1) {
    u32DurationUs += (u16Frame & 1U) != 0 ? u32OneSymbolUs : u32ZeroSymbolUs;
  }
  // All supported frames have the same leading one at bit 11.
  return u32DurationUs;
}

}  // namespace

bool IsValidCommand(Command eCommand) {
  for (Command eSupported : kCommands) {
    if (eCommand == eSupported) {
      return true;
    }
  }
  return false;
}

uint16_t Encode(Command eCommand) {
  if (!IsValidCommand(eCommand)) {
    return 0;
  }
  return (kPrefix << kCommandBits) | static_cast<uint8_t>(eCommand);
}

bool IsValidFrameCount(uint8_t u8FrameCount) {
  return u8FrameCount != 0 && u8FrameCount <= kMaxFrameCount;
}

bool IsValidConfiguration(const ProtocolConfig& stConfig) {
  if (!IsValidFrameCount(stConfig.u8FrameCount) ||
      stConfig.u8CarrierKhz < kMinCarrierKhz ||
      stConfig.u8CarrierKhz > kMaxCarrierKhz ||
      !IsValidTiming(stConfig.u16LongMarkUs) ||
      !IsValidTiming(stConfig.u16ShortMarkUs) ||
      !IsValidTiming(stConfig.u16ShortSpaceUs) ||
      !IsValidTiming(stConfig.u16LongSpaceUs) ||
      stConfig.u16LongMarkUs <= stConfig.u16ShortMarkUs ||
      stConfig.u16LongSpaceUs <= stConfig.u16ShortSpaceUs ||
      stConfig.u32FramePeriodUs > kMaxFramePeriodUs) {
    return false;
  }

  // Backend overhead must fit in the gap even for the longest command.
  for (Command eCommand : kCommands) {
    if (stConfig.u32FramePeriodUs <
        GetDurationUs(Encode(eCommand), stConfig) + kMinTrailingSilenceUs) {
      return false;
    }
  }
  return true;
}

bool GenerateWaveform(Command eCommand, const ProtocolConfig& stConfig,
                      Waveform& stWaveform) {
  const uint16_t u16Frame = Encode(eCommand);
  if (u16Frame == 0 || !IsValidConfiguration(stConfig)) {
    return false;
  }

  stWaveform = BuildWaveform(u16Frame, stConfig);
  stWaveform.u32TrailingSilenceUs =
      stConfig.u32FramePeriodUs - stWaveform.u32DurationUs;
  return true;
}

}  // namespace da2010x
