#include <Arduino.h>
#include <gtest/gtest.h>
#include <stdint.h>

#include <IRremote.hpp>
#include <vector>

#include "daewoo_da2010x.h"

namespace {

struct CarrierAttachment {
  uint8_t pin;
  uint32_t frequency_hz;
  uint8_t resolution;
};

struct Esp32Hardware {
  uint32_t now_us = 0;
  bool carrier_attached = false;
  bool allow_attach = true;
  bool allow_detach = true;
  std::vector<CarrierAttachment> attachments;
  std::vector<uint16_t> marks_us;
  unsigned detach_count = 0;
};

Esp32Hardware hardware;

}  // namespace

MockIrSender IrSender;

uint32_t micros() { return hardware.now_us++; }

void pinMode(uint8_t, uint8_t) { hardware.carrier_attached = false; }

void digitalWrite(uint8_t, uint8_t) {}

bool ledcAttach(uint8_t pin, uint32_t frequency_hz, uint8_t resolution) {
  if (!hardware.allow_attach || hardware.carrier_attached) {
    return false;
  }
  hardware.attachments.push_back({pin, frequency_hz, resolution});
  hardware.carrier_attached = true;
  return true;
}

bool ledcDetach(uint8_t) {
  if (!hardware.allow_detach || !hardware.carrier_attached) {
    return false;
  }
  ++hardware.detach_count;
  hardware.carrier_attached = false;
  return true;
}

void MockIrSender::begin(uint8_t pin, bool, uint8_t) { setSendPin(pin); }

void MockIrSender::setSendPin(uint8_t pin) { pin_ = pin; }

void MockIrSender::sendRaw(const uint16_t* timings_us, uint8_t count,
                           uint8_t carrier_khz) {
  // IRremote 4.7.1 skips reattaching LEDC for the same pin and carrier.
  if (last_pin_ != pin_ || last_carrier_khz_ != carrier_khz) {
    ledcAttach(pin_, carrier_khz * 1000U, 8);
    last_pin_ = pin_;
    last_carrier_khz_ = carrier_khz;
  }
  for (uint8_t index = 0; index < count; ++index) {
    if (index % 2 == 0) {
      mark(timings_us[index]);
    } else {
      space(timings_us[index]);
    }
  }
}

void MockIrSender::mark(uint16_t duration_us) {
  if (hardware.carrier_attached) {
    hardware.marks_us.push_back(duration_us);
  }
  hardware.now_us += duration_us;
}

void MockIrSender::space(uint16_t duration_us) {
  hardware.now_us += duration_us;
}

namespace da2010x {
namespace {

class Esp32BackendTest : public ::testing::Test {
 protected:
  void SetUp() override {
    hardware = Esp32Hardware{};
    IrSender = MockIrSender{};
  }
};

TEST_F(Esp32BackendTest, ReattachesCarrierForEveryFrameAndCommand) {
  DaewooDA2010X heater;
  ASSERT_TRUE(heater.Begin(4));
  EXPECT_TRUE(hardware.attachments.empty());
  ASSERT_TRUE(heater.Power());
  ASSERT_TRUE(heater.Power());
  ASSERT_EQ(hardware.attachments.size(), 6);
  EXPECT_EQ(hardware.detach_count, 6);
  EXPECT_EQ(hardware.marks_us.size(), 72);
  EXPECT_FALSE(hardware.carrier_attached);
  for (const CarrierAttachment& attachment : hardware.attachments) {
    EXPECT_EQ(attachment.pin, 4);
    EXPECT_EQ(attachment.frequency_hz, 38000);
    EXPECT_EQ(attachment.resolution, 8);
  }
}

TEST_F(Esp32BackendTest, AppliesNewCarrierAfterReinitialization) {
  DaewooDA2010X heater;
  ASSERT_TRUE(heater.Begin(4));
  ASSERT_TRUE(heater.Send(Command::kHeatLevel, 1));
  ASSERT_TRUE(heater.Begin(5));
  ASSERT_TRUE(heater.SetCarrierFrequency(40));
  ASSERT_TRUE(heater.Send(Command::kHeatLevel, 1));
  ASSERT_EQ(hardware.attachments.size(), 2);
  EXPECT_EQ(hardware.attachments.back().pin, 5);
  EXPECT_EQ(hardware.attachments.back().frequency_hz, 40000);
  EXPECT_EQ(hardware.marks_us.size(), 24);
}

TEST_F(Esp32BackendTest, ReportsCarrierAttachFailureBeforeTheFirstMark) {
  DaewooDA2010X heater;
  ASSERT_TRUE(heater.Begin(4));
  hardware.allow_attach = false;
  EXPECT_FALSE(heater.Power());
  EXPECT_EQ(heater.GetLastError(), Error::kBackendFailure);
  EXPECT_TRUE(hardware.marks_us.empty());
  EXPECT_EQ(hardware.detach_count, 0);
}

TEST_F(Esp32BackendTest, ReportsCarrierReleaseFailureAndAbortsRepeats) {
  DaewooDA2010X heater;
  ASSERT_TRUE(heater.Begin(4));
  hardware.allow_detach = false;
  EXPECT_FALSE(heater.Power());
  EXPECT_EQ(heater.GetLastError(), Error::kBackendFailure);
  EXPECT_EQ(hardware.marks_us.size(), 12);
  EXPECT_FALSE(hardware.carrier_attached);
}

}  // namespace
}  // namespace da2010x
