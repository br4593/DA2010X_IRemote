#include <Arduino.h>
#include <gtest/gtest.h>
#include <stdint.h>

#include <IRremote.hpp>
#include <vector>

#include "daewoo_da2010x.h"

namespace {

struct CarrierAttachment {
  uint8_t u8Pin;
  uint32_t u32FrequencyHz;
  uint8_t u8Resolution;
};

struct Esp32Hardware {
  uint32_t u32NowUs = 0;
  bool bCarrierAttached = false;
  bool bAllowAttach = true;
  bool bAllowDetach = true;
  std::vector<CarrierAttachment> vecAttachments;
  std::vector<uint16_t> vecMarksUs;
  unsigned uDetachCount = 0;
};

Esp32Hardware g_stHardware;

}  // namespace

MockIrSender IrSender;

uint32_t micros() { return g_stHardware.u32NowUs++; }

void pinMode(uint8_t, uint8_t) { g_stHardware.bCarrierAttached = false; }

void digitalWrite(uint8_t, uint8_t) {}

bool ledcAttach(uint8_t u8Pin, uint32_t u32FrequencyHz, uint8_t u8Resolution) {
  if (!g_stHardware.bAllowAttach || g_stHardware.bCarrierAttached) {
    return false;
  }
  g_stHardware.vecAttachments.push_back({u8Pin, u32FrequencyHz, u8Resolution});
  g_stHardware.bCarrierAttached = true;
  return true;
}

bool ledcDetach(uint8_t) {
  if (!g_stHardware.bAllowDetach || !g_stHardware.bCarrierAttached) {
    return false;
  }
  ++g_stHardware.uDetachCount;
  g_stHardware.bCarrierAttached = false;
  return true;
}

void MockIrSender::begin(uint8_t u8Pin, bool, uint8_t) { setSendPin(u8Pin); }

void MockIrSender::setSendPin(uint8_t u8Pin) { m_u8Pin = u8Pin; }

void MockIrSender::sendRaw(const uint16_t* pu16TimingsUs, uint8_t u8Count,
                           uint8_t u8CarrierKhz) {
  // IRremote 4.7.1 skips reattaching LEDC for the same pin and carrier.
  if (m_u8LastPin != m_u8Pin || m_u8LastCarrierKhz != u8CarrierKhz) {
    ledcAttach(m_u8Pin, u8CarrierKhz * 1000U, 8);
    m_u8LastPin = m_u8Pin;
    m_u8LastCarrierKhz = u8CarrierKhz;
  }
  for (uint8_t u8Index = 0; u8Index < u8Count; ++u8Index) {
    if (u8Index % 2 == 0) {
      mark(pu16TimingsUs[u8Index]);
    } else {
      space(pu16TimingsUs[u8Index]);
    }
  }
}

void MockIrSender::mark(uint16_t u16DurationUs) {
  if (g_stHardware.bCarrierAttached) {
    g_stHardware.vecMarksUs.push_back(u16DurationUs);
  }
  g_stHardware.u32NowUs += u16DurationUs;
}

void MockIrSender::space(uint16_t u16DurationUs) {
  g_stHardware.u32NowUs += u16DurationUs;
}

namespace da2010x {
namespace {

class Esp32BackendTest : public ::testing::Test {
 protected:
  void SetUp() override {
    g_stHardware = Esp32Hardware{};
    IrSender = MockIrSender{};
  }
};

TEST_F(Esp32BackendTest, ReattachesCarrierForEveryFrameAndCommand) {
  DaewooDA2010X objHeater;
  ASSERT_TRUE(objHeater.Begin(4));
  EXPECT_TRUE(g_stHardware.vecAttachments.empty());
  ASSERT_TRUE(objHeater.Power());
  ASSERT_TRUE(objHeater.Power());
  ASSERT_EQ(g_stHardware.vecAttachments.size(), 6);
  EXPECT_EQ(g_stHardware.uDetachCount, 6);
  EXPECT_EQ(g_stHardware.vecMarksUs.size(), 72);
  EXPECT_FALSE(g_stHardware.bCarrierAttached);
  for (const CarrierAttachment& stAttachment : g_stHardware.vecAttachments) {
    EXPECT_EQ(stAttachment.u8Pin, 4);
    EXPECT_EQ(stAttachment.u32FrequencyHz, 38000);
    EXPECT_EQ(stAttachment.u8Resolution, 8);
  }
}

TEST_F(Esp32BackendTest, AppliesNewCarrierAfterReinitialization) {
  DaewooDA2010X objHeater;
  ASSERT_TRUE(objHeater.Begin(4));
  ASSERT_TRUE(objHeater.Send(Command::kHeatLevel, 1));
  ASSERT_TRUE(objHeater.Begin(5));
  ASSERT_TRUE(objHeater.SetCarrierFrequency(40));
  ASSERT_TRUE(objHeater.Send(Command::kHeatLevel, 1));
  ASSERT_EQ(g_stHardware.vecAttachments.size(), 2);
  EXPECT_EQ(g_stHardware.vecAttachments.back().u8Pin, 5);
  EXPECT_EQ(g_stHardware.vecAttachments.back().u32FrequencyHz, 40000);
  EXPECT_EQ(g_stHardware.vecMarksUs.size(), 24);
}

TEST_F(Esp32BackendTest, ReportsCarrierAttachFailureBeforeTheFirstMark) {
  DaewooDA2010X objHeater;
  ASSERT_TRUE(objHeater.Begin(4));
  g_stHardware.bAllowAttach = false;
  EXPECT_FALSE(objHeater.Power());
  EXPECT_EQ(objHeater.GetLastError(), Error::kBackendFailure);
  EXPECT_TRUE(g_stHardware.vecMarksUs.empty());
  EXPECT_EQ(g_stHardware.uDetachCount, 0);
}

TEST_F(Esp32BackendTest, ReportsCarrierReleaseFailureAndAbortsRepeats) {
  DaewooDA2010X objHeater;
  ASSERT_TRUE(objHeater.Begin(4));
  g_stHardware.bAllowDetach = false;
  EXPECT_FALSE(objHeater.Power());
  EXPECT_EQ(objHeater.GetLastError(), Error::kBackendFailure);
  EXPECT_EQ(g_stHardware.vecMarksUs.size(), 12);
  EXPECT_FALSE(g_stHardware.bCarrierAttached);
}

}  // namespace
}  // namespace da2010x
