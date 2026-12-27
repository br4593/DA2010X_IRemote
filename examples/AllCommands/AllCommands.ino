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
  if (!heater.Begin(kTransmitPin)) {
    Serial.println(F("Initialization failed."));
    return;
  }

  Serial.println(F("Send one key per line with a newline or carriage return."));
  Serial.println(F("p Power, r Rotation, u Temp Up, d Temp Down"));
  Serial.println(F("l Heat Level, t Timer, a Animation"));
}

void loop() {
  if (!heater.IsInitialized()) {
    return;
  }

  bool sent = false;
  switch (ReadKey()) {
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
    case 'l':
      sent = heater.HeatLevel();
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
