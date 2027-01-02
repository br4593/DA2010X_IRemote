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
  for (uint16_t u16Value = 0; u16Value <= 255; ++u16Value) {
    const bool bExpected = u16Value == 1 || u16Value == 2 || u16Value == 4 ||
                           u16Value == 8 || u16Value == 16 || u16Value == 32 ||
                           u16Value == 63;
    const auto eCommand = static_cast<Command>(u16Value);
    EXPECT_EQ(IsValidCommand(eCommand), bExpected) << u16Value;
    if (!bExpected) {
      EXPECT_EQ(Encode(eCommand), 0) << u16Value;
    }
  }
}

TEST(ProtocolTest, GeneratesEveryPowerTimingInPhysicalOrder) {
  constexpr uint16_t kExpected[] = {
      1300, 400,  1300, 400,  450, 1250, 1300, 400,  1300, 400,  450,  1250,
      450,  1250, 450,  1250, 450, 1250, 450,  1250, 450,  1250, 1300,
  };
  Waveform stWaveform;
  ASSERT_TRUE(GenerateWaveform(Command::kPower, ProtocolConfig{}, stWaveform));
  EXPECT_EQ(kRawTimingCount, 23);
  ASSERT_EQ(sizeof(stWaveform.au16TimingsUs), sizeof(kExpected));
  for (uint8_t u8Index = 0; u8Index < kRawTimingCount; ++u8Index) {
    EXPECT_EQ(stWaveform.au16TimingsUs[u8Index], kExpected[u8Index])
        << +u8Index;
  }
}

TEST(ProtocolTest, GeneratesEveryHeatLevelTimingInPhysicalOrder) {
  constexpr uint16_t kExpected[] = {
      1300, 400,  1300, 400,  450,  1250, 1300, 400,  1300, 400,  450, 1250,
      450,  1250, 450,  1250, 1300, 400,  450,  1250, 450,  1250, 450,
  };
  Waveform stWaveform;
  ASSERT_TRUE(
      GenerateWaveform(Command::kHeatLevel, ProtocolConfig{}, stWaveform));
  for (uint8_t u8Index = 0; u8Index < kRawTimingCount; ++u8Index) {
    EXPECT_EQ(stWaveform.au16TimingsUs[u8Index], kExpected[u8Index])
        << +u8Index;
  }
}

TEST(ProtocolTest, PreservesOutputOnFailure) {
  Waveform stWaveform;
  stWaveform.u32DurationUs = 10;
  stWaveform.u32TrailingSilenceUs = 20;
  stWaveform.au16TimingsUs[0] = 30;
  EXPECT_FALSE(GenerateWaveform(static_cast<Command>(0xFF), ProtocolConfig{},
                                stWaveform));
  ProtocolConfig stInvalid;
  stInvalid.u16ShortSpaceUs = 0;
  EXPECT_FALSE(GenerateWaveform(Command::kHeatLevel, stInvalid, stWaveform));
  EXPECT_EQ(stWaveform.u32DurationUs, 10);
  EXPECT_EQ(stWaveform.u32TrailingSilenceUs, 20);
  EXPECT_EQ(stWaveform.au16TimingsUs[0], 30);
}

}  // namespace
}  // namespace da2010x
