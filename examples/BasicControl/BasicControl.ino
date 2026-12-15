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

}  // namespace

void setup() {
  Serial.begin(115200);
  heater.Begin(kTransmitPin);
  PrintStatus();
}

void loop() {
  if (Serial.available() == 0) {
    return;
  }

  const int input = Serial.read();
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
