#include <gtest/gtest.h>
#include <stdint.h>

#include "da2010x_protocol.h"

namespace da2010x {
namespace {

TEST(ProtocolTest, EncodesAllSupportedCommands) {
  EXPECT_EQ(kPrefix, 0x36);
  EXPECT_EQ(Encode(Command::kPower), 0xD81);
  EXPECT_EQ(Encode(Command::kRotation), 0xD82);
  EXPECT_EQ(Encode(Command::kTempUp), 0xD84);
  EXPECT_EQ(Encode(Command::kHeatLevel), 0xD88);
  EXPECT_EQ(Encode(Command::kTimer), 0xD90);
  EXPECT_EQ(Encode(Command::kTempDown), 0xDA0);
  EXPECT_EQ(Encode(Command::kAnimation), 0xDBF);
}

TEST(ProtocolTest, RejectsUnsupportedBitFields) {
  for (uint16_t value = 0; value <= 255; ++value) {
    const bool expected = value == 1 || value == 2 || value == 4 ||
                          value == 8 || value == 16 || value == 32 ||
                          value == 63;
    const auto command = static_cast<Command>(value);
    EXPECT_EQ(IsValidCommand(command), expected) << value;
    if (!expected) {
      EXPECT_EQ(Encode(command), 0) << value;
    }
  }
}

TEST(ProtocolTest, GeneratesEveryPowerTimingInPhysicalOrder) {
  constexpr uint16_t kExpected[] = {
      1300, 400,  1300, 400,  450, 1250, 1300, 400,  1300, 400,  450,  1250,
      450,  1250, 450,  1250, 450, 1250, 450,  1250, 450,  1250, 1300,
  };
  Waveform waveform;
  ASSERT_TRUE(GenerateWaveform(Command::kPower, ProtocolConfig{}, waveform));
  EXPECT_EQ(kRawTimingCount, 23);
  ASSERT_EQ(sizeof(waveform.timings_us), sizeof(kExpected));
  for (uint8_t index = 0; index < kRawTimingCount; ++index) {
    EXPECT_EQ(waveform.timings_us[index], kExpected[index]) << +index;
  }
}

TEST(ProtocolTest, GeneratesEveryHeatLevelTimingInPhysicalOrder) {
  constexpr uint16_t kExpected[] = {
      1300, 400,  1300, 400,  450,  1250, 1300, 400,  1300, 400,  450, 1250,
      450,  1250, 450,  1250, 1300, 400,  450,  1250, 450,  1250, 450,
  };
  Waveform waveform;
  ASSERT_TRUE(
      GenerateWaveform(Command::kHeatLevel, ProtocolConfig{}, waveform));
  for (uint8_t index = 0; index < kRawTimingCount; ++index) {
    EXPECT_EQ(waveform.timings_us[index], kExpected[index]) << +index;
  }
}

TEST(ProtocolTest, PreservesOutputOnFailure) {
  Waveform waveform;
  waveform.duration_us = 10;
  waveform.trailing_silence_us = 20;
  waveform.timings_us[0] = 30;
  EXPECT_FALSE(
      GenerateWaveform(static_cast<Command>(0xFF), ProtocolConfig{}, waveform));
  ProtocolConfig invalid;
  invalid.short_space_us = 0;
  EXPECT_FALSE(GenerateWaveform(Command::kHeatLevel, invalid, waveform));
  EXPECT_EQ(waveform.duration_us, 10);
  EXPECT_EQ(waveform.trailing_silence_us, 20);
  EXPECT_EQ(waveform.timings_us[0], 30);
}

}  // namespace
}  // namespace da2010x
