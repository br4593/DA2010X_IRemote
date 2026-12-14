#include <Arduino.h>
#include <daewoo_da2010x.h>
#include <stdint.h>

namespace {

// D4 on AVR Uno/Nano, GPIO4 on the documented ESP32 development boards.
constexpr uint8_t kTransmitPin = 4;
da2010x::DaewooDA2010X heater;

}  // namespace

void setup() {
  Serial.begin(115200);
  if (!heater.Begin(kTransmitPin)) {
    Serial.println(F("Initialization failed."));
    return;
  }

  Serial.println(F("Enter p to transmit Power."));
}

void loop() {
  if (heater.IsInitialized() && Serial.available() > 0 &&
      Serial.read() == 'p' && !heater.Power()) {
    Serial.println(F("Transmission failed."));
  }
}
