#include <Arduino.h>
#include <daewoo_da2010x.h>
#include <stdint.h>

namespace {

constexpr uint8_t kTransmitPin = 4;
da2010x::DaewooDA2010X g_objHeater;

// Returns the key from a completed one-character line, or '\0' otherwise.
char ReadKey() {
  static char s_cKey = '\0';
  static uint8_t s_u8Length = 0;

  if (Serial.available() == 0) {
    return '\0';
  }
  const char cInput = static_cast<char>(Serial.read());
  if (cInput != '\r' && cInput != '\n') {
    s_cKey = cInput;
    // Saturate at two so a long line cannot wrap back to a valid length.
    if (s_u8Length < 2) {
      ++s_u8Length;
    }
    return '\0';
  }

  const uint8_t u8LineLength = s_u8Length;
  s_u8Length = 0;
  if (u8LineLength > 1) {
    Serial.println(F("Enter exactly one key per line."));
  }
  return u8LineLength == 1 ? s_cKey : '\0';
}

}  // namespace

void setup() {
  Serial.begin(115200);

  // Experimental settings. Compare playback against the original remote.
  da2010x::ProtocolConfig stConfig = g_objHeater.GetConfiguration();
  stConfig.u8CarrierKhz = 39;
  stConfig.u8FrameCount = 2;
  stConfig.u16LongMarkUs = 1280;
  stConfig.u16ShortMarkUs = 470;
  stConfig.u16ShortSpaceUs = 420;
  stConfig.u16LongSpaceUs = 1230;
  stConfig.u32FramePeriodUs = 27400;
  if (!g_objHeater.SetConfiguration(stConfig) ||
      !g_objHeater.Begin(kTransmitPin)) {
    Serial.println(F("Configuration or initialization failed."));
    return;
  }

  Serial.println(
      F("Enter l to transmit Heat Level with experimental timings."));
  Serial.println(F("Send one key per line with a newline or carriage return."));
}

void loop() {
  if (g_objHeater.IsInitialized() && ReadKey() == 'l' &&
      !g_objHeater.HeatLevel()) {
    Serial.println(F("Transmission failed."));
  }
}
