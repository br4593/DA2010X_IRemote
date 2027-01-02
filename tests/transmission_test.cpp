#include <gtest/gtest.h>
#include <stdint.h>

#include "da2010x_protocol.h"
#include "daewoo_da2010x.h"
#include "fake_transmission_backend.h"
#include "transmission_backend.h"

namespace da2010x {
namespace {

TEST(TransmissionTest, RequiresInitializationWithoutSendingDuringBegin) {
  FakeTransmissionBackend objBackend;
  DaewooDA2010X objHeater(objBackend);
  EXPECT_FALSE(objHeater.IsInitialized());
  EXPECT_EQ(objHeater.GetLastError(), Error::kNone);
  EXPECT_FALSE(objHeater.Power());
  EXPECT_EQ(objHeater.GetLastError(), Error::kNotInitialized);
  EXPECT_TRUE(objBackend.vecFrames.empty());

  ASSERT_TRUE(objHeater.Begin(4));
  ASSERT_EQ(objBackend.vecInitializedPins.size(), 1);
  EXPECT_EQ(objBackend.vecInitializedPins.front(), 4);
  EXPECT_TRUE(objHeater.IsInitialized());
  EXPECT_EQ(objHeater.GetLastError(), Error::kNone);
  EXPECT_TRUE(objBackend.vecFrames.empty());
}

TEST(TransmissionTest, DisablesSendingAfterFailedReinitialization) {
  FakeTransmissionBackend objBackend;
  DaewooDA2010X objHeater(objBackend);
  ASSERT_TRUE(objHeater.Begin(4));

  objBackend.bInitializeSuccess = false;
  EXPECT_FALSE(objHeater.Begin(8));
  EXPECT_EQ(objHeater.GetLastError(), Error::kBackendFailure);
  EXPECT_FALSE(objHeater.IsInitialized());
  EXPECT_FALSE(objHeater.Power());
  EXPECT_TRUE(objBackend.vecFrames.empty());
}

TEST(TransmissionTest, SendsWithConfiguredCarrierAndCount) {
  FakeTransmissionBackend objBackend;
  DaewooDA2010X objHeater(objBackend);
  ASSERT_TRUE(objHeater.Begin(4));
  ASSERT_TRUE(objHeater.SetCarrierFrequency(39));
  ASSERT_TRUE(objHeater.SetFrameCount(2));

  ASSERT_TRUE(objHeater.HeatLevel());
  ASSERT_EQ(objBackend.vecFrames.size(), 2);
  Waveform stExpected;
  ASSERT_TRUE(
      GenerateWaveform(Command::kHeatLevel, ProtocolConfig{}, stExpected));
  for (const auto& stFrame : objBackend.vecFrames) {
    EXPECT_EQ(stFrame.u8TxPin, 4);
    EXPECT_EQ(stFrame.u8CarrierKhz, 39);
    EXPECT_EQ(stFrame.stWaveform.u32DurationUs, stExpected.u32DurationUs);
    EXPECT_EQ(stFrame.stWaveform.u32TrailingSilenceUs,
              stExpected.u32TrailingSilenceUs);
    for (uint8_t u8Index = 0; u8Index < kRawTimingCount; ++u8Index) {
      EXPECT_EQ(stFrame.stWaveform.au16TimingsUs[u8Index],
                stExpected.au16TimingsUs[u8Index]);
    }
  }
}

TEST(TransmissionTest, OverridesCountForOneCommand) {
  FakeTransmissionBackend objBackend;
  DaewooDA2010X objHeater(objBackend);
  ASSERT_TRUE(objHeater.Begin(4));
  ASSERT_TRUE(objHeater.Send(Command::kRotation, 1));
  ASSERT_EQ(objBackend.vecFrames.size(), 1);
  EXPECT_EQ(objHeater.GetFrameCount(), 3);
  ASSERT_TRUE(objHeater.Rotation());
  EXPECT_EQ(objBackend.vecFrames.size(), 4);
}

TEST(TransmissionTest, AccountsForBackendOverheadAcrossClockRollover) {
  FakeTransmissionBackend objBackend;
  objBackend.u32NowUs = UINT32_MAX - 100;
  objBackend.u32SendOverheadUs = 200;
  const uint32_t u32FirstStartUs = objBackend.u32NowUs;
  DaewooDA2010X objHeater(objBackend);
  ASSERT_TRUE(objHeater.Begin(4));
  ASSERT_TRUE(objHeater.Power());
  ASSERT_EQ(objBackend.vecFrames.size(), 3);
  EXPECT_EQ(objBackend.vecFrames[0].u32StartUs, u32FirstStartUs);
  EXPECT_EQ(objBackend.vecFrames[1].u32StartUs - u32FirstStartUs, 27200);
  EXPECT_EQ(objBackend.vecFrames[2].u32StartUs - u32FirstStartUs, 54400);
  EXPECT_EQ(objBackend.u32NowUs - u32FirstStartUs, 81600);
}

TEST(TransmissionTest, RejectsInvalidCommandAndOverrideBeforeSending) {
  FakeTransmissionBackend objBackend;
  DaewooDA2010X objHeater(objBackend);
  ASSERT_TRUE(objHeater.Begin(4));
  EXPECT_FALSE(objHeater.Send(static_cast<Command>(0x03)));
  EXPECT_EQ(objHeater.GetLastError(), Error::kInvalidCommand);
  EXPECT_FALSE(objHeater.Send(Command::kPower, 0));
  EXPECT_EQ(objHeater.GetLastError(), Error::kInvalidFrameCount);
  EXPECT_TRUE(objBackend.vecFrames.empty());
}

TEST(TransmissionTest, ReportsObservableSendFailure) {
  FakeTransmissionBackend objBackend;
  objBackend.bSendSuccess = false;
  DaewooDA2010X objHeater(objBackend);
  ASSERT_TRUE(objHeater.Begin(4));
  EXPECT_FALSE(objHeater.Power());
  EXPECT_EQ(objHeater.GetLastError(), Error::kBackendFailure);
  EXPECT_TRUE(objBackend.vecFrames.empty());
}

TEST(TransmissionTest, AbortsRepeatsAfterFrameOverrunsPeriod) {
  FakeTransmissionBackend objBackend;
  objBackend.u32SendOverheadUs = 7201;
  DaewooDA2010X objHeater(objBackend);
  ASSERT_TRUE(objHeater.Begin(4));
  EXPECT_FALSE(objHeater.Power());
  EXPECT_EQ(objHeater.GetLastError(), Error::kTimingOverrun);
  EXPECT_EQ(objBackend.vecFrames.size(), 1);
}

TEST(TransmissionTest, AbortsRepeatsWhenClockWakesTooLate) {
  FakeTransmissionBackend objBackend;
  objBackend.u32WaitLatenessUs = TransmissionBackend::kMaxWaitLatenessUs + 1;
  DaewooDA2010X objHeater(objBackend);
  ASSERT_TRUE(objHeater.Begin(4));
  EXPECT_FALSE(objHeater.Power());
  EXPECT_EQ(objHeater.GetLastError(), Error::kTimingOverrun);
  EXPECT_EQ(objBackend.vecFrames.size(), 1);
}

TEST(TransmissionTest, AcceptsLateWakeAfterFinalFrame) {
  FakeTransmissionBackend objBackend;
  objBackend.u32WaitLatenessUs = TransmissionBackend::kMaxWaitLatenessUs + 1;
  DaewooDA2010X objHeater(objBackend);
  ASSERT_TRUE(objHeater.Begin(4));
  EXPECT_TRUE(objHeater.Send(Command::kPower, 1));
  EXPECT_EQ(objHeater.GetLastError(), Error::kNone);
  EXPECT_EQ(objBackend.vecFrames.size(), 1);
}

TEST(TransmissionTest, PreservesPeriodAfterToleratedWakeLateness) {
  FakeTransmissionBackend objBackend;
  objBackend.u32WaitLatenessUs = TransmissionBackend::kMaxWaitLatenessUs;
  DaewooDA2010X objHeater(objBackend);
  ASSERT_TRUE(objHeater.Begin(4));
  ASSERT_TRUE(objHeater.Power());
  ASSERT_EQ(objBackend.vecFrames.size(), 3);
  EXPECT_EQ(objBackend.vecFrames[1].u32StartUs, 27300);
  EXPECT_EQ(objBackend.vecFrames[2].u32StartUs, 54600);
}

}  // namespace
}  // namespace da2010x
