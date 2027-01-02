#include <gtest/gtest.h>

#include "da2010x_protocol.h"

namespace da2010x {
namespace {

TEST(TimingTest, CalculatesNominalDurationAndSilence) {
  Waveform stWaveform;
  ASSERT_TRUE(GenerateWaveform(Command::kPower, ProtocolConfig{}, stWaveform));
  EXPECT_EQ(stWaveform.u32DurationUs, 20000);
  EXPECT_EQ(stWaveform.u32TrailingSilenceUs, 7200);
  EXPECT_EQ(stWaveform.u32DurationUs + stWaveform.u32TrailingSilenceUs, 27200);

  ASSERT_TRUE(
      GenerateWaveform(Command::kHeatLevel, ProtocolConfig{}, stWaveform));
  EXPECT_EQ(stWaveform.u32DurationUs, 19150);
  EXPECT_EQ(stWaveform.u32TrailingSilenceUs, 8050);
  EXPECT_EQ(stWaveform.u32DurationUs + stWaveform.u32TrailingSilenceUs, 27200);
}

TEST(TimingTest, UsesActualConfiguredTimingsForTrailingSilence) {
  ProtocolConfig stConfig;
  stConfig.u16LongMarkUs = 1400;
  stConfig.u16ShortMarkUs = 500;
  stConfig.u16ShortSpaceUs = 420;
  stConfig.u16LongSpaceUs = 1230;
  stConfig.u32FramePeriodUs = 28000;

  Waveform stWaveform;
  ASSERT_TRUE(GenerateWaveform(Command::kAnimation, stConfig, stWaveform));
  EXPECT_EQ(stWaveform.u32DurationUs, 21240);
  EXPECT_EQ(stWaveform.u32TrailingSilenceUs, 6760);
  EXPECT_EQ(stWaveform.au16TimingsUs[kRawTimingCount - 1], 1400);
}

TEST(TimingTest, ValidatesAgainstLongestCommandWithCustomSymbols) {
  ProtocolConfig stConfig;
  stConfig.u16LongSpaceUs = 3000;
  stConfig.u32FramePeriodUs = 33249;
  EXPECT_FALSE(IsValidConfiguration(stConfig));
  stConfig.u32FramePeriodUs = 33250;
  Waveform stWaveform;
  ASSERT_TRUE(GenerateWaveform(Command::kPower, stConfig, stWaveform));
  EXPECT_EQ(stWaveform.u32DurationUs, 32250);
  EXPECT_EQ(stWaveform.u32TrailingSilenceUs, 1000);
}

}  // namespace
}  // namespace da2010x
