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
da2010x::DaewooDA2010X heater;
bool awaiting_frame_count = false;
char input_character = '\0';
bool extra_characters = false;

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

void HandleInput(char input) {
  if (input == 'h') {
    awaiting_frame_count = false;
    PrintHelp();
    return;
  }
  if (input == 'r') {
    awaiting_frame_count = true;
    Serial.print(F("Enter a frame count from 1 to "));
    Serial.println(da2010x::kMaxFrameCount);
    return;
  }
  if (awaiting_frame_count) {
    if (input >= '1' && input <= '9' &&
        heater.SetFrameCount(static_cast<uint8_t>(input - '0'))) {
      awaiting_frame_count = false;
      Serial.println(F("Frame count updated."));
    } else {
      Serial.println(F("Invalid frame count. Try again or enter h to cancel."));
    }
    return;
  }

  if (input < '1' || input > '7') {
    Serial.println(F("Unknown input. Enter h for help."));
    return;
  }

  if (heater.Send(kMenuCommands[input - '1'])) {
    Serial.println(F("Sent."));
  } else {
    Serial.print(F("Transmission error code "));
    Serial.println(static_cast<uint8_t>(heater.GetLastError()));
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  if (!heater.Begin(kTransmitPin)) {
    Serial.println(F("Initialization failed."));
    return;
  }
  PrintHelp();
}

void loop() {
  if (!heater.IsInitialized() || Serial.available() == 0) {
    return;
  }

  const char input = static_cast<char>(Serial.read());
  if (input == '\r' || input == '\n') {
    if (extra_characters) {
      Serial.println(F("Enter exactly one key per line."));
    } else if (input_character != '\0') {
      HandleInput(input_character);
    }
    input_character = '\0';
    extra_characters = false;
  } else if (input_character == '\0' && input != '\0') {
    input_character = input;
  } else {
    extra_characters = true;
  }
}
