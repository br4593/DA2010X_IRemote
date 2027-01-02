#include <Arduino.h>
#include <gtest/gtest.h>
#include <stdint.h>

#include <string>
#include <vector>

#include "daewoo_da2010x.h"
#include "fake_transmission_backend.h"
#include "irremote_backend.h"

FakeSerial Serial;

// Headers used by the sketches are included above, so their include guards
// keep the declarations out of these namespaces.
namespace basic_control {
#include "../examples/BasicControl/BasicControl.ino"
}  // namespace basic_control
namespace all_commands {
#include "../examples/AllCommands/AllCommands.ino"
}  // namespace all_commands
namespace serial_control {
#include "../examples/SerialControl/SerialControl.ino"
}  // namespace serial_control
namespace custom_configuration {
#include "../examples/CustomConfiguration/CustomConfiguration.ino"
}  // namespace custom_configuration

namespace da2010x {
namespace {

FakeTransmissionBackend& GetFakeBackend() {
  static FakeTransmissionBackend s_objBackend;
  return s_objBackend;
}

struct Sketch {
  const char* szName;
  void (*pfnSetup)();
  void (*pfnLoop)();
  char cKey;
  Command eCommand;
  uint8_t u8FrameCount;
};

class ExampleInputTest : public ::testing::TestWithParam<Sketch> {
 protected:
  void SetUp() override {
    Serial.strInput.clear();
    GetFakeBackend().vecFrames.clear();
    GetParam().pfnSetup();
  }

  // Returns the number of frames sent in response to strInput.
  size_t CountFrames(const std::string& strInput) {
    GetFakeBackend().vecFrames.clear();
    Serial.strInput = strInput;
    while (!Serial.strInput.empty()) {
      GetParam().pfnLoop();
    }
    return GetFakeBackend().vecFrames.size();
  }
};

TEST_P(ExampleInputTest, StaysIdleWithoutInput) {
  GetParam().pfnLoop();
  EXPECT_TRUE(GetFakeBackend().vecFrames.empty());
}

TEST_P(ExampleInputTest, SendsOnceForOneKeyLine) {
  const std::string strKey(1, GetParam().cKey);
  for (const char* szEnding : {"\n", "\r", "\r\n"}) {
    ASSERT_EQ(CountFrames(strKey + szEnding), GetParam().u8FrameCount);
    ProtocolConfig stConfig;
    if (GetParam().pfnLoop == custom_configuration::loop) {
      stConfig = custom_configuration::g_objHeater.GetConfiguration();
    }
    Waveform stExpected;
    ASSERT_TRUE(GenerateWaveform(GetParam().eCommand, stConfig, stExpected));
    for (uint8_t u8Index = 0; u8Index < kRawTimingCount; ++u8Index) {
      EXPECT_EQ(GetFakeBackend().vecFrames[0].stWaveform.au16TimingsUs[u8Index],
                stExpected.au16TimingsUs[u8Index]);
    }
  }
}

TEST_P(ExampleInputTest, IgnoresLongerLinesAndRecovers) {
  const std::string strKey(1, GetParam().cKey);
  EXPECT_EQ(CountFrames("help\n"), 0);
  EXPECT_EQ(CountFrames("start\n"), 0);
  EXPECT_EQ(CountFrames(strKey + strKey + "\n"), 0);
  // An eight-bit length counter would wrap to one here.
  EXPECT_EQ(CountFrames(std::string(257, GetParam().cKey) + "\n"), 0);
  EXPECT_EQ(CountFrames("\n\r\n"), 0);
  EXPECT_EQ(CountFrames(strKey + "\n"), GetParam().u8FrameCount);
}

INSTANTIATE_TEST_SUITE_P(
    Sketches, ExampleInputTest,
    ::testing::Values(Sketch{"BasicControl", basic_control::setup,
                             basic_control::loop, 'p', Command::kPower, 3},
                      Sketch{"AllCommands", all_commands::setup,
                             all_commands::loop, 'a', Command::kAnimation, 3},
                      Sketch{"SerialControl", serial_control::setup,
                             serial_control::loop, '1', Command::kPower, 3},
                      Sketch{"CustomConfiguration", custom_configuration::setup,
                             custom_configuration::loop, 'l',
                             Command::kHeatLevel, 2}),
    [](const ::testing::TestParamInfo<Sketch>& stInfo) {
      return std::string(stInfo.param.szName);
    });

}  // namespace

TransmissionBackend& GetIrremoteBackend() { return GetFakeBackend(); }

}  // namespace da2010x
