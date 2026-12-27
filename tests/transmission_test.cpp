#include <gtest/gtest.h>
#include <stdint.h>

#include "da2010x_protocol.h"
#include "daewoo_da2010x.h"
#include "fake_transmission_backend.h"
#include "transmission_backend.h"

namespace da2010x {
namespace {

TEST(TransmissionTest, RequiresInitializationWithoutSendingDuringBegin) {
  FakeTransmissionBackend backend;
  DaewooDA2010X heater(backend);
  EXPECT_FALSE(heater.IsInitialized());
  EXPECT_EQ(heater.GetLastError(), Error::kNone);
  EXPECT_FALSE(heater.Power());
  EXPECT_EQ(heater.GetLastError(), Error::kNotInitialized);
  EXPECT_TRUE(backend.frames.empty());

  ASSERT_TRUE(heater.Begin(4));
  ASSERT_EQ(backend.initialized_pins.size(), 1);
  EXPECT_EQ(backend.initialized_pins.front(), 4);
  EXPECT_TRUE(heater.IsInitialized());
  EXPECT_EQ(heater.GetLastError(), Error::kNone);
  EXPECT_TRUE(backend.frames.empty());
}

TEST(TransmissionTest, DisablesSendingAfterFailedReinitialization) {
  FakeTransmissionBackend backend;
  DaewooDA2010X heater(backend);
  ASSERT_TRUE(heater.Begin(4));

  backend.initialize_success = false;
  EXPECT_FALSE(heater.Begin(8));
  EXPECT_EQ(heater.GetLastError(), Error::kBackendFailure);
  EXPECT_FALSE(heater.IsInitialized());
  EXPECT_FALSE(heater.Power());
  EXPECT_TRUE(backend.frames.empty());
}

TEST(TransmissionTest, SendsWithConfiguredCarrierAndCount) {
  FakeTransmissionBackend backend;
  DaewooDA2010X heater(backend);
  ASSERT_TRUE(heater.Begin(4));
  ASSERT_TRUE(heater.SetCarrierFrequency(39));
  ASSERT_TRUE(heater.SetFrameCount(2));

  ASSERT_TRUE(heater.HeatLevel());
  ASSERT_EQ(backend.frames.size(), 2);
  Waveform expected;
  ASSERT_TRUE(
      GenerateWaveform(Command::kHeatLevel, ProtocolConfig{}, expected));
  for (const auto& frame : backend.frames) {
    EXPECT_EQ(frame.tx_pin, 4);
    EXPECT_EQ(frame.carrier_khz, 39);
    EXPECT_EQ(frame.waveform.duration_us, expected.duration_us);
    EXPECT_EQ(frame.waveform.trailing_silence_us, expected.trailing_silence_us);
    for (uint8_t index = 0; index < kRawTimingCount; ++index) {
      EXPECT_EQ(frame.waveform.timings_us[index], expected.timings_us[index]);
    }
  }
}

TEST(TransmissionTest, OverridesCountForOneCommand) {
  FakeTransmissionBackend backend;
  DaewooDA2010X heater(backend);
  ASSERT_TRUE(heater.Begin(4));
  ASSERT_TRUE(heater.Send(Command::kRotation, 1));
  ASSERT_EQ(backend.frames.size(), 1);
  EXPECT_EQ(heater.GetFrameCount(), 3);
  ASSERT_TRUE(heater.Rotation());
  EXPECT_EQ(backend.frames.size(), 4);
}

TEST(TransmissionTest, AccountsForBackendOverheadAcrossClockRollover) {
  FakeTransmissionBackend backend;
  backend.now_us = UINT32_MAX - 100;
  backend.send_overhead_us = 200;
  const uint32_t first_start_us = backend.now_us;
  DaewooDA2010X heater(backend);
  ASSERT_TRUE(heater.Begin(4));
  ASSERT_TRUE(heater.Power());
  ASSERT_EQ(backend.frames.size(), 3);
  EXPECT_EQ(backend.frames[0].start_us, first_start_us);
  EXPECT_EQ(backend.frames[1].start_us - first_start_us, 27200);
  EXPECT_EQ(backend.frames[2].start_us - first_start_us, 54400);
  EXPECT_EQ(backend.now_us - first_start_us, 81600);
}

TEST(TransmissionTest, RejectsInvalidCommandAndOverrideBeforeSending) {
  FakeTransmissionBackend backend;
  DaewooDA2010X heater(backend);
  ASSERT_TRUE(heater.Begin(4));
  EXPECT_FALSE(heater.Send(static_cast<Command>(0x03)));
  EXPECT_EQ(heater.GetLastError(), Error::kInvalidCommand);
  EXPECT_FALSE(heater.Send(Command::kPower, 0));
  EXPECT_EQ(heater.GetLastError(), Error::kInvalidFrameCount);
  EXPECT_TRUE(backend.frames.empty());
}

TEST(TransmissionTest, ReportsObservableSendFailure) {
  FakeTransmissionBackend backend;
  backend.send_success = false;
  DaewooDA2010X heater(backend);
  ASSERT_TRUE(heater.Begin(4));
  EXPECT_FALSE(heater.Power());
  EXPECT_EQ(heater.GetLastError(), Error::kBackendFailure);
  EXPECT_TRUE(backend.frames.empty());
}

TEST(TransmissionTest, AbortsRepeatsAfterFrameOverrunsPeriod) {
  FakeTransmissionBackend backend;
  backend.send_overhead_us = 7201;
  DaewooDA2010X heater(backend);
  ASSERT_TRUE(heater.Begin(4));
  EXPECT_FALSE(heater.Power());
  EXPECT_EQ(heater.GetLastError(), Error::kTimingOverrun);
  EXPECT_EQ(backend.frames.size(), 1);
}

TEST(TransmissionTest, AbortsRepeatsWhenClockWakesTooLate) {
  FakeTransmissionBackend backend;
  backend.wait_lateness_us = TransmissionBackend::kMaxWaitLatenessUs + 1;
  DaewooDA2010X heater(backend);
  ASSERT_TRUE(heater.Begin(4));
  EXPECT_FALSE(heater.Power());
  EXPECT_EQ(heater.GetLastError(), Error::kTimingOverrun);
  EXPECT_EQ(backend.frames.size(), 1);
}

TEST(TransmissionTest, AcceptsLateWakeAfterFinalFrame) {
  FakeTransmissionBackend backend;
  backend.wait_lateness_us = TransmissionBackend::kMaxWaitLatenessUs + 1;
  DaewooDA2010X heater(backend);
  ASSERT_TRUE(heater.Begin(4));
  EXPECT_TRUE(heater.Send(Command::kPower, 1));
  EXPECT_EQ(heater.GetLastError(), Error::kNone);
  EXPECT_EQ(backend.frames.size(), 1);
}

TEST(TransmissionTest, PreservesPeriodAfterToleratedWakeLateness) {
  FakeTransmissionBackend backend;
  backend.wait_lateness_us = TransmissionBackend::kMaxWaitLatenessUs;
  DaewooDA2010X heater(backend);
  ASSERT_TRUE(heater.Begin(4));
  ASSERT_TRUE(heater.Power());
  ASSERT_EQ(backend.frames.size(), 3);
  EXPECT_EQ(backend.frames[1].start_us, 27300);
  EXPECT_EQ(backend.frames[2].start_us, 54600);
}

}  // namespace
}  // namespace da2010x
