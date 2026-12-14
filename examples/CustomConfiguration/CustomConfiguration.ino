#include <Arduino.h>
#include <daewoo_da2010x.h>
#include <stdint.h>

namespace {

constexpr uint8_t kTransmitPin = 4;
da2010x::DaewooDA2010X heater;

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

  Serial.println(F("Enter s to transmit Sun with experimental timings."));
}

void loop() {
  if (heater.IsInitialized() && Serial.available() > 0 &&
      Serial.read() == 's' && !heater.Sun()) {
    Serial.println(F("Transmission failed."));
  }
}
