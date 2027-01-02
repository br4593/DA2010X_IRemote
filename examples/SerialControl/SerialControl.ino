#include <Arduino.h>
#include <daewoo_da2010x.h>
#include <stdint.h>

namespace {

constexpr uint8_t kTransmitPin = 4;
constexpr da2010x::Command kMenuCommands[] = {
    da2010x::Command::kPower,     da2010x::Command::kRotation,
    da2010x::Command::kTempUp,    da2010x::Command::kTempDown,
    da2010x::Command::kHeatLevel, da2010x::Command::kTimer,
    da2010x::Command::kAnimation,
};
da2010x::DaewooDA2010X g_objHeater;
bool g_bAwaitingFrameCount = false;
char g_cInputCharacter = '\0';
bool g_bExtraCharacters = false;

void PrintHelp() {
  Serial.println(F("Daewoo DA2010X IR Controller"));
  Serial.println(F("1 - Power"));
  Serial.println(F("2 - Rotation"));
  Serial.println(F("3 - Temperature Up"));
  Serial.println(F("4 - Temperature Down"));
  Serial.println(F("5 - Heat Level"));
  Serial.println(F("6 - Timer"));
  Serial.println(F("7 - Animation"));
  Serial.println(F("r - Configure frame count"));
  Serial.println(F("h - Show help"));
  Serial.println(F("Send one key per line with a newline or carriage return."));
}

void HandleInput(char cInput) {
  if (cInput == 'h') {
    g_bAwaitingFrameCount = false;
    PrintHelp();
    return;
  }
  if (cInput == 'r') {
    g_bAwaitingFrameCount = true;
    Serial.print(F("Enter a frame count from 1 to "));
    Serial.println(da2010x::kMaxFrameCount);
    return;
  }
  if (g_bAwaitingFrameCount) {
    if (cInput >= '1' && cInput <= '9' &&
        g_objHeater.SetFrameCount(static_cast<uint8_t>(cInput - '0'))) {
      g_bAwaitingFrameCount = false;
      Serial.println(F("Frame count updated."));
    } else {
      Serial.println(F("Invalid frame count. Try again or enter h to cancel."));
    }
    return;
  }

  if (cInput < '1' || cInput > '7') {
    Serial.println(F("Unknown input. Enter h for help."));
    return;
  }

  if (g_objHeater.Send(kMenuCommands[cInput - '1'])) {
    Serial.println(F("Sent."));
  } else {
    Serial.print(F("Transmission error code "));
    Serial.println(static_cast<uint8_t>(g_objHeater.GetLastError()));
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  if (!g_objHeater.Begin(kTransmitPin)) {
    Serial.println(F("Initialization failed."));
    return;
  }
  PrintHelp();
}

void loop() {
  if (!g_objHeater.IsInitialized() || Serial.available() == 0) {
    return;
  }

  const char cInput = static_cast<char>(Serial.read());
  if (cInput == '\r' || cInput == '\n') {
    if (g_bExtraCharacters) {
      Serial.println(F("Enter exactly one key per line."));
    } else if (g_cInputCharacter != '\0') {
      HandleInput(g_cInputCharacter);
    }
    g_cInputCharacter = '\0';
    g_bExtraCharacters = false;
  } else if (g_cInputCharacter == '\0' && cInput != '\0') {
    g_cInputCharacter = cInput;
  } else {
    g_bExtraCharacters = true;
  }
}
