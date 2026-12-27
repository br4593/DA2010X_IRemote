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
  static FakeTransmissionBackend backend;
  return backend;
}

struct Sketch {
  const char* name;
  void (*setup)();
  void (*loop)();
  char key;
  Command command;
  uint8_t frame_count;
};

class ExampleInputTest : public ::testing::TestWithParam<Sketch> {
 protected:
  void SetUp() override {
    Serial.input.clear();
    GetFakeBackend().frames.clear();
    GetParam().setup();
  }

  // Returns the number of frames sent in response to input.
  size_t CountFrames(const std::string& input) {
    GetFakeBackend().frames.clear();
    Serial.input = input;
    while (!Serial.input.empty()) {
      GetParam().loop();
    }
    return GetFakeBackend().frames.size();
  }
};

TEST_P(ExampleInputTest, StaysIdleWithoutInput) {
  GetParam().loop();
  EXPECT_TRUE(GetFakeBackend().frames.empty());
}

TEST_P(ExampleInputTest, SendsOnceForOneKeyLine) {
  const std::string key(1, GetParam().key);
  for (const char* ending : {"\n", "\r", "\r\n"}) {
    ASSERT_EQ(CountFrames(key + ending), GetParam().frame_count);
    ProtocolConfig config;
    if (GetParam().loop == custom_configuration::loop) {
      config = custom_configuration::heater.GetConfiguration();
    }
    Waveform expected;
    ASSERT_TRUE(GenerateWaveform(GetParam().command, config, expected));
    for (uint8_t index = 0; index < kRawTimingCount; ++index) {
      EXPECT_EQ(GetFakeBackend().frames[0].waveform.timings_us[index],
                expected.timings_us[index]);
    }
  }
}

TEST_P(ExampleInputTest, IgnoresLongerLinesAndRecovers) {
  const std::string key(1, GetParam().key);
  EXPECT_EQ(CountFrames("help\n"), 0);
  EXPECT_EQ(CountFrames("start\n"), 0);
  EXPECT_EQ(CountFrames(key + key + "\n"), 0);
  // An eight-bit length counter would wrap to one here.
  EXPECT_EQ(CountFrames(std::string(257, GetParam().key) + "\n"), 0);
  EXPECT_EQ(CountFrames("\n\r\n"), 0);
  EXPECT_EQ(CountFrames(key + "\n"), GetParam().frame_count);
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
    [](const ::testing::TestParamInfo<Sketch>& info) {
      return std::string(info.param.name);
    });

}  // namespace

TransmissionBackend& GetIrremoteBackend() { return GetFakeBackend(); }

}  // namespace da2010x
