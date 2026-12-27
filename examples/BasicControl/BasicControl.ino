#include <Arduino.h>
#include <daewoo_da2010x.h>
#include <stdint.h>

namespace {

// D4 on AVR Uno/Nano, GPIO4 on the documented ESP32 development boards.
constexpr uint8_t kTransmitPin = 4;
da2010x::DaewooDA2010X heater;

void PrintStatus() {
  if (!heater.IsInitialized()) {
    Serial.print(F("IR initialization failed on pin "));
    Serial.println(kTransmitPin);
    return;
  }

  Serial.print(F("IR ready on pin "));
  Serial.println(kTransmitPin);
  Serial.println(F("Enter p to send Power or h to show status."));
  Serial.println(F("Send one key per line with a newline or carriage return."));
}

void PrintSendError() {
  const da2010x::Error error = heater.GetLastError();
  switch (error) {
    case da2010x::Error::kBackendFailure:
      Serial.println(F("Transmission failed (kBackendFailure)."));
      break;
    case da2010x::Error::kTimingOverrun:
      Serial.println(F("Transmission failed (kTimingOverrun)."));
      break;
    default:
      Serial.print(F("Transmission failed with error code "));
      Serial.println(static_cast<uint8_t>(error));
      break;
  }
}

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
  heater.Begin(kTransmitPin);
  PrintStatus();
}

void loop() {
  const char input = ReadKey();
  if (input == 'h') {
    PrintStatus();
  } else if (input == 'p') {
    if (!heater.IsInitialized()) {
      PrintStatus();
    } else if (heater.Power()) {
      Serial.println(F("Power sent."));
    } else {
      PrintSendError();
    }
  }
}
