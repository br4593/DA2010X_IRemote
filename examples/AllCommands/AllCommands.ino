#include <Arduino.h>
#include <daewoo_da2010x.h>
#include <stdint.h>

namespace {

constexpr uint8_t kTransmitPin = 4;
da2010x::DaewooDA2010X heater;

}  // namespace

void setup() {
  Serial.begin(115200);
  if (!heater.Begin(kTransmitPin)) {
    Serial.println(F("Initialization failed."));
    return;
  }

  Serial.println(F("Send one letter for one button command."));
  Serial.println(F("p Power, r Rotation, u Temp Up, d Temp Down"));
  Serial.println(F("s Sun, t Timer, a Animation"));
}

void loop() {
  if (!heater.IsInitialized() || Serial.available() == 0) {
    return;
  }

  bool sent = false;
  switch (Serial.read()) {
    case 'p':
      sent = heater.Power();
      break;
    case 'r':
      sent = heater.Rotation();
      break;
    case 'u':
      sent = heater.TempUp();
      break;
    case 'd':
      sent = heater.TempDown();
      break;
    case 's':
      sent = heater.Sun();
      break;
    case 't':
      sent = heater.Timer();
      break;
    case 'a':
      sent = heater.Animation();
      break;
    default:
      return;
  }
  if (sent) {
    Serial.println(F("Command sent."));
  } else {
    Serial.println(F("Transmission failed."));
  }
}
