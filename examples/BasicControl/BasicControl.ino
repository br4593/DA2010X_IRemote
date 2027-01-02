#include <Arduino.h>
#include <daewoo_da2010x.h>
#include <stdint.h>

namespace {

// D4 on AVR Uno/Nano, GPIO4 on the documented ESP32 development boards.
constexpr uint8_t kTransmitPin = 4;
da2010x::DaewooDA2010X g_objHeater;

void PrintStatus() {
  if (!g_objHeater.IsInitialized()) {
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
  const da2010x::Error eError = g_objHeater.GetLastError();
  switch (eError) {
    case da2010x::Error::kBackendFailure:
      Serial.println(F("Transmission failed (kBackendFailure)."));
      break;
    case da2010x::Error::kTimingOverrun:
      Serial.println(F("Transmission failed (kTimingOverrun)."));
      break;
    default:
      Serial.print(F("Transmission failed with error code "));
      Serial.println(static_cast<uint8_t>(eError));
      break;
  }
}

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
  g_objHeater.Begin(kTransmitPin);
  PrintStatus();
}

void loop() {
  const char cInput = ReadKey();
  if (cInput == 'h') {
    PrintStatus();
  } else if (cInput == 'p') {
    if (!g_objHeater.IsInitialized()) {
      PrintStatus();
    } else if (g_objHeater.Power()) {
      Serial.println(F("Power sent."));
    } else {
      PrintSendError();
    }
  }
}
