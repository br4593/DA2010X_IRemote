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
  if (!g_objHeater.Begin(kTransmitPin)) {
    Serial.println(F("Initialization failed."));
    return;
  }

  Serial.println(F("Send one key per line with a newline or carriage return."));
  Serial.println(F("p Power, r Rotation, u Temp Up, d Temp Down"));
  Serial.println(F("l Heat Level, t Timer, a Animation"));
}

void loop() {
  if (!g_objHeater.IsInitialized()) {
    return;
  }

  bool bSent = false;
  switch (ReadKey()) {
    case 'p':
      bSent = g_objHeater.Power();
      break;
    case 'r':
      bSent = g_objHeater.Rotation();
      break;
    case 'u':
      bSent = g_objHeater.TempUp();
      break;
    case 'd':
      bSent = g_objHeater.TempDown();
      break;
    case 'l':
      bSent = g_objHeater.HeatLevel();
      break;
    case 't':
      bSent = g_objHeater.Timer();
      break;
    case 'a':
      bSent = g_objHeater.Animation();
      break;
    default:
      return;
  }
  if (bSent) {
    Serial.println(F("Command sent."));
  } else {
    Serial.println(F("Transmission failed."));
  }
}
