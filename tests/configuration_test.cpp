#include <gtest/gtest.h>
#include <stdint.h>

#include "da2010x_protocol.h"
#include "daewoo_da2010x.h"
#include "fake_transmission_backend.h"

namespace da2010x {
namespace {

TEST(ConfigurationTest, UsesProvisionalDefaults) {
  const ProtocolConfig config;
  EXPECT_TRUE(IsValidConfiguration(config));
  EXPECT_EQ(config.carrier_khz, 38);
  EXPECT_EQ(config.frame_count, 3);
  EXPECT_EQ(config.long_mark_us, 1300);
  EXPECT_EQ(config.short_mark_us, 450);
  EXPECT_EQ(config.short_space_us, 400);
  EXPECT_EQ(config.long_space_us, 1250);
  EXPECT_EQ(config.frame_period_us, 27200);
}

TEST(ConfigurationTest, RejectsInvalidFrameCountAndCarrier) {
  EXPECT_FALSE(IsValidFrameCount(0));
  EXPECT_TRUE(IsValidFrameCount(1));
  EXPECT_TRUE(IsValidFrameCount(8));
  EXPECT_FALSE(IsValidFrameCount(9));
  EXPECT_FALSE(IsValidFrameCount(UINT8_MAX));

  ProtocolConfig config;
  config.carrier_khz = 29;
  EXPECT_FALSE(IsValidConfiguration(config));
  config.carrier_khz = 30;
  EXPECT_TRUE(IsValidConfiguration(config));
  config.carrier_khz = 60;
  EXPECT_TRUE(IsValidConfiguration(config));
  config.carrier_khz = 61;
  EXPECT_FALSE(IsValidConfiguration(config));
}

TEST(ConfigurationTest, RejectsInvalidDurations) {
  ProtocolConfig config;
  config.long_mark_us = 0;
  EXPECT_FALSE(IsValidConfiguration(config));
  config = ProtocolConfig{};
  config.short_mark_us = 99;
  EXPECT_FALSE(IsValidConfiguration(config));
  config = ProtocolConfig{};
  config.long_space_us = 4001;
  EXPECT_FALSE(IsValidConfiguration(config));
  config = ProtocolConfig{};
  config.short_space_us = config.long_space_us;
  EXPECT_FALSE(IsValidConfiguration(config));
  config = ProtocolConfig{};
  config.long_mark_us = config.short_mark_us;
  EXPECT_FALSE(IsValidConfiguration(config));
}

TEST(ConfigurationTest, RejectsTimingsThatExceedBoundedFramePeriod) {
  ProtocolConfig config;
  config.frame_period_us = 0;
  EXPECT_FALSE(IsValidConfiguration(config));
  config.frame_period_us = 20000;
  EXPECT_FALSE(IsValidConfiguration(config));
  config.frame_period_us = 20999;
  EXPECT_FALSE(IsValidConfiguration(config));
  config.frame_period_us = 21000;
  EXPECT_TRUE(IsValidConfiguration(config));
  config.frame_period_us = 50000;
  EXPECT_TRUE(IsValidConfiguration(config));
  config.frame_period_us = 50001;
  EXPECT_FALSE(IsValidConfiguration(config));
  config.frame_period_us = UINT32_MAX;
  EXPECT_FALSE(IsValidConfiguration(config));

  config.frame_period_us = 50000;
  config.long_mark_us = 4000;
  config.short_mark_us = 3999;
  config.long_space_us = 4000;
  config.short_space_us = 3999;
  EXPECT_FALSE(IsValidConfiguration(config));
  config.long_space_us = UINT16_MAX;
  EXPECT_FALSE(IsValidConfiguration(config));
}

TEST(ConfigurationTest, PreservesValidSettingsAfterRejection) {
  FakeTransmissionBackend backend;
  DaewooDA2010X heater(backend);

  ASSERT_TRUE(heater.SetFrameCount(5));
  ASSERT_TRUE(heater.SetCarrierFrequency(40));
  EXPECT_FALSE(heater.SetFrameCount(0));
  EXPECT_EQ(heater.GetLastError(), Error::kInvalidFrameCount);
  EXPECT_FALSE(heater.SetCarrierFrequency(200));
  EXPECT_EQ(heater.GetLastError(), Error::kInvalidConfiguration);

  ProtocolConfig config = heater.GetConfiguration();
  config.carrier_khz = 50;
  config.frame_count = 2;
  config.frame_period_us = 1;
  EXPECT_FALSE(heater.SetConfiguration(config));
  EXPECT_EQ(heater.GetConfiguration().frame_period_us, 27200);
  EXPECT_EQ(heater.GetFrameCount(), 5);
  EXPECT_EQ(heater.GetCarrierFrequency(), 40);
  EXPECT_FALSE(heater.IsInitialized());
  EXPECT_TRUE(backend.frames.empty());
}

}  // namespace
}  // namespace da2010x
