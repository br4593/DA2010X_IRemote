#include <gtest/gtest.h>

#include "da2010x_protocol.h"

namespace da2010x {
namespace {

TEST(TimingTest, CalculatesNominalDurationAndSilence) {
  Waveform waveform;
  ASSERT_TRUE(GenerateWaveform(Command::kPower, ProtocolConfig{}, waveform));
  EXPECT_EQ(waveform.duration_us, 20000);
  EXPECT_EQ(waveform.trailing_silence_us, 7200);
  EXPECT_EQ(waveform.duration_us + waveform.trailing_silence_us, 27200);

  ASSERT_TRUE(
      GenerateWaveform(Command::kHeatLevel, ProtocolConfig{}, waveform));
  EXPECT_EQ(waveform.duration_us, 19150);
  EXPECT_EQ(waveform.trailing_silence_us, 8050);
  EXPECT_EQ(waveform.duration_us + waveform.trailing_silence_us, 27200);
}

TEST(TimingTest, UsesActualConfiguredTimingsForTrailingSilence) {
  ProtocolConfig config;
  config.long_mark_us = 1400;
  config.short_mark_us = 500;
  config.short_space_us = 420;
  config.long_space_us = 1230;
  config.frame_period_us = 28000;

  Waveform waveform;
  ASSERT_TRUE(GenerateWaveform(Command::kAnimation, config, waveform));
  EXPECT_EQ(waveform.duration_us, 21240);
  EXPECT_EQ(waveform.trailing_silence_us, 6760);
  EXPECT_EQ(waveform.timings_us[kRawTimingCount - 1], 1400);
}

TEST(TimingTest, ValidatesAgainstLongestCommandWithCustomSymbols) {
  ProtocolConfig config;
  config.long_space_us = 3000;
  config.frame_period_us = 33249;
  EXPECT_FALSE(IsValidConfiguration(config));
  config.frame_period_us = 33250;
  Waveform waveform;
  ASSERT_TRUE(GenerateWaveform(Command::kPower, config, waveform));
  EXPECT_EQ(waveform.duration_us, 32250);
  EXPECT_EQ(waveform.trailing_silence_us, 1000);
}

}  // namespace
}  // namespace da2010x
