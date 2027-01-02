#include <gtest/gtest.h>
#include <stdint.h>

#include "da2010x_protocol.h"
#include "daewoo_da2010x.h"
#include "fake_transmission_backend.h"

namespace da2010x {
namespace {

TEST(ConfigurationTest, UsesProvisionalDefaults) {
  const ProtocolConfig stConfig;
  EXPECT_TRUE(IsValidConfiguration(stConfig));
  EXPECT_EQ(stConfig.u8CarrierKhz, 38);
  EXPECT_EQ(stConfig.u8FrameCount, 3);
  EXPECT_EQ(stConfig.u16LongMarkUs, 1300);
  EXPECT_EQ(stConfig.u16ShortMarkUs, 450);
  EXPECT_EQ(stConfig.u16ShortSpaceUs, 400);
  EXPECT_EQ(stConfig.u16LongSpaceUs, 1250);
  EXPECT_EQ(stConfig.u32FramePeriodUs, 27200);
}

TEST(ConfigurationTest, RejectsInvalidFrameCountAndCarrier) {
  EXPECT_FALSE(IsValidFrameCount(0));
  EXPECT_TRUE(IsValidFrameCount(1));
  EXPECT_TRUE(IsValidFrameCount(8));
  EXPECT_FALSE(IsValidFrameCount(9));
  EXPECT_FALSE(IsValidFrameCount(UINT8_MAX));

  ProtocolConfig stConfig;
  stConfig.u8CarrierKhz = 29;
  EXPECT_FALSE(IsValidConfiguration(stConfig));
  stConfig.u8CarrierKhz = 30;
  EXPECT_TRUE(IsValidConfiguration(stConfig));
  stConfig.u8CarrierKhz = 60;
  EXPECT_TRUE(IsValidConfiguration(stConfig));
  stConfig.u8CarrierKhz = 61;
  EXPECT_FALSE(IsValidConfiguration(stConfig));
}

TEST(ConfigurationTest, RejectsInvalidDurations) {
  ProtocolConfig stConfig;
  stConfig.u16LongMarkUs = 0;
  EXPECT_FALSE(IsValidConfiguration(stConfig));
  stConfig = ProtocolConfig{};
  stConfig.u16ShortMarkUs = 99;
  EXPECT_FALSE(IsValidConfiguration(stConfig));
  stConfig = ProtocolConfig{};
  stConfig.u16LongSpaceUs = 4001;
  EXPECT_FALSE(IsValidConfiguration(stConfig));
  stConfig = ProtocolConfig{};
  stConfig.u16ShortSpaceUs = stConfig.u16LongSpaceUs;
  EXPECT_FALSE(IsValidConfiguration(stConfig));
  stConfig = ProtocolConfig{};
  stConfig.u16LongMarkUs = stConfig.u16ShortMarkUs;
  EXPECT_FALSE(IsValidConfiguration(stConfig));
}

TEST(ConfigurationTest, RejectsTimingsThatExceedBoundedFramePeriod) {
  ProtocolConfig stConfig;
  stConfig.u32FramePeriodUs = 0;
  EXPECT_FALSE(IsValidConfiguration(stConfig));
  stConfig.u32FramePeriodUs = 20000;
  EXPECT_FALSE(IsValidConfiguration(stConfig));
  stConfig.u32FramePeriodUs = 20999;
  EXPECT_FALSE(IsValidConfiguration(stConfig));
  stConfig.u32FramePeriodUs = 21000;
  EXPECT_TRUE(IsValidConfiguration(stConfig));
  stConfig.u32FramePeriodUs = 50000;
  EXPECT_TRUE(IsValidConfiguration(stConfig));
  stConfig.u32FramePeriodUs = 50001;
  EXPECT_FALSE(IsValidConfiguration(stConfig));
  stConfig.u32FramePeriodUs = UINT32_MAX;
  EXPECT_FALSE(IsValidConfiguration(stConfig));

  stConfig.u32FramePeriodUs = 50000;
  stConfig.u16LongMarkUs = 4000;
  stConfig.u16ShortMarkUs = 3999;
  stConfig.u16LongSpaceUs = 4000;
  stConfig.u16ShortSpaceUs = 3999;
  EXPECT_FALSE(IsValidConfiguration(stConfig));
  stConfig.u16LongSpaceUs = UINT16_MAX;
  EXPECT_FALSE(IsValidConfiguration(stConfig));
}

TEST(ConfigurationTest, PreservesValidSettingsAfterRejection) {
  FakeTransmissionBackend objBackend;
  DaewooDA2010X objHeater(objBackend);

  ASSERT_TRUE(objHeater.SetFrameCount(5));
  ASSERT_TRUE(objHeater.SetCarrierFrequency(40));
  EXPECT_FALSE(objHeater.SetFrameCount(0));
  EXPECT_EQ(objHeater.GetLastError(), Error::kInvalidFrameCount);
  EXPECT_FALSE(objHeater.SetCarrierFrequency(200));
  EXPECT_EQ(objHeater.GetLastError(), Error::kInvalidConfiguration);

  ProtocolConfig stConfig = objHeater.GetConfiguration();
  stConfig.u8CarrierKhz = 50;
  stConfig.u8FrameCount = 2;
  stConfig.u32FramePeriodUs = 1;
  EXPECT_FALSE(objHeater.SetConfiguration(stConfig));
  EXPECT_EQ(objHeater.GetConfiguration().u32FramePeriodUs, 27200);
  EXPECT_EQ(objHeater.GetFrameCount(), 5);
  EXPECT_EQ(objHeater.GetCarrierFrequency(), 40);
  EXPECT_FALSE(objHeater.IsInitialized());
  EXPECT_TRUE(objBackend.vecFrames.empty());
}

}  // namespace
}  // namespace da2010x
