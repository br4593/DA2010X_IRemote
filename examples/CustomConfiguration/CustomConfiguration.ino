#include <Arduino.h>
#include <daewoo_da2010x.h>
#include <stdint.h>

namespace {

constexpr uint8_t kTransmitPin = 4;
da2010x::DaewooDA2010X heater;

// Returns the key from a completed one-character line, or '\0' otherwise.
char ReadKey() {
  static char key = '\0';
  static uint8_t length = 0;

  if (Serial.available() == 0) {
    return '\0';
  }
  const char input = static_cast<char>(Serial.read());
  if (input != '\r' && input != '\n') {
    key = input;
    // Saturate at two so a long line cannot wrap back to a valid length.
    if (length < 2) {
      ++length;
    }
    return '\0';
  }

  const uint8_t line_length = length;
  length = 0;
  if (line_length > 1) {
    Serial.println(F("Enter exactly one key per line."));
  }
  return line_length == 1 ? key : '\0';
}

}  // namespace

void setup() {
  Serial.begin(115200);

  // Experimental settings. Compare playback against the original remote.
  da2010x::ProtocolConfig config = heater.GetConfiguration();
  config.carrier_khz = 39;
  config.frame_count = 2;
  config.long_mark_us = 1280;
  config.short_mark_us = 470;
  config.short_space_us = 420;
  config.long_space_us = 1230;
  config.frame_period_us = 27400;
  if (!heater.SetConfiguration(config) || !heater.Begin(kTransmitPin)) {
    Serial.println(F("Configuration or initialization failed."));
    return;
  }

  Serial.println(
      F("Enter l to transmit Heat Level with experimental timings."));
  Serial.println(F("Send one key per line with a newline or carriage return."));
}

void loop() {
  if (heater.IsInitialized() && ReadKey() == 'l' && !heater.HeatLevel()) {
    Serial.println(F("Transmission failed."));
  }
}
