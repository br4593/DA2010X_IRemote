# User manual

## Heater and remote

The library sends the seven recorded or reconstructed button commands of the Daewoo DA2010X heater remote. The heater communicates no state or acknowledgment back to the transmitter. Power, Rotation, and Animation may toggle state. Other heater models or remote variants need their own validation.

## Hardware

Use an Arduino Uno R3 or classic ATmega328P Nano, or one of the documented ESP32 development boards, plus a 940 nm IR LED, current-limiting resistor, transistor driver, and a shared ground. Use a USB cable for upload and serial input. See [Hardware](HARDWARE.md) for wiring and pin selection.

## Arduino IDE installation

1. Install the Arduino AVR Boards or the Espressif Arduino ESP32 core for your board through Boards Manager.
2. In Library Manager, select **IRremote** by Armin Joachimsmeyer and install version **4.4.1**.
3. Make a ZIP with a top-level `DaewooDA2010X` folder containing `library.properties`, `src/`, and `examples/`. In the IDE, choose **Sketch → Include Library → Add .ZIP Library** and select it.
4. Choose your board and port. Open **File → Examples → DaewooDA2010X → BasicControl** and upload. The classic Nano may require **ATmega328P (Old Bootloader)** in the IDE for some hardware.

## PlatformIO installation

Add `https://github.com/br4593/DA2010X_IRemote.git` to your application's `lib_deps`. PlatformIO then installs IRremote as a dependency.

To use a local copy instead, place the library folder in your application's `lib/DaewooDA2010X/` directory. Ensure `lib/DaewooDA2010X/library.json` and `lib/DaewooDA2010X/src/daewoo_da2010x.h` are present. An Uno environment for a local copy can use these settings.

```ini
[env:uno]
platform = atmelavr@5.1.0
board = uno
framework = arduino
lib_deps = z3t0/IRremote@4.4.1
monitor_speed = 115200
```

Inside this library's own checkout, `pio run` builds BasicControl for all configured environments. Use `pio run -e uno -t upload` for a connected Uno and `pio device monitor -b 115200` to open the serial monitor. See [Contributing](../CONTRIBUTING.md) for selecting other sketches.

## First application

1. Build the driver and connect it to D4 or GPIO4 as described in [Hardware](HARDWARE.md).
2. Upload BasicControl and open Serial Monitor at 115200 baud with **Newline** or **Carriage return** enabled. The sketch reports initialization and leaves the transmitter idle. If you opened the monitor after startup, enter `h` to see the status again.
3. Verify the output separately from the heater using the [validation procedure](VALIDATION.md). During a supervised test, point the LED at the heater receiver and enter `p` to send Power once.

All example sketches accept one key per line and ignore longer lines.

- **AllCommands** accepts `p` for Power, `r` for Rotation, `u` for Temperature Up, `d` for Temperature Down, `l` for Heat Level, `t` for Timer, and `a` for Animation.
- **SerialControl** displays its menu when you enter `h`. Enter `r` followed by a separate digit from 1 through 8 to update the frame count without transmitting.
- **CustomConfiguration** accepts `l` to send Heat Level with the experimental settings.

## Sending and configuration

Use the [BasicControl sketch](../examples/BasicControl/BasicControl.ino) as a copyable application. The following sketch demonstrates a per-call repeat override and configuration. Enter `t` to send Timer once with the override.

```cpp
#include <Arduino.h>
#include <daewoo_da2010x.h>

da2010x::DaewooDA2010X g_objHeater;
char g_cKey = '\0';
uint8_t g_u8LineLength = 0;

void setup() {
  Serial.begin(115200);
  if (!g_objHeater.SetFrameCount(3) || !g_objHeater.SetCarrierFrequency(38) ||
      !g_objHeater.Begin(4)) {
    Serial.println("Setup failed.");
    return;
  }
  Serial.println("Enter t to send Timer with two frames.");
}

void loop() {
  if (Serial.available() == 0) {
    return;
  }
  const char cInput = static_cast<char>(Serial.read());
  if (cInput != '\r' && cInput != '\n') {
    g_cKey = cInput;
    if (g_u8LineLength < 2) {
      ++g_u8LineLength;
    }
    return;
  }

  // Act only on a line that holds exactly one key.
  const bool bSend = g_u8LineLength == 1 && g_cKey == 't';
  g_u8LineLength = 0;
  if (bSend && g_objHeater.IsInitialized() &&
      !g_objHeater.Send(da2010x::Command::kTimer, 2)) {
    Serial.print("Transmission error code ");
    Serial.println(static_cast<uint8_t>(g_objHeater.GetLastError()));
  }
}
```

- **Frame count** is the total number of IR frames per press. The default is 3 and valid values are 1–8. The optional second argument to `Send` applies to that call only. At default timing, 3 frames block for about 81.6 ms including the final gap.
- **Carrier frequency** is in whole kHz, with a range of 30–60 and an assumed default of 38. Measure the original remote before tuning carrier.
- **Advanced timing** is set with `GetConfiguration()` and `SetConfiguration()`. The latter accepts the complete configuration or preserves previous settings. The [CustomConfiguration sketch](../examples/CustomConfiguration/CustomConfiguration.ino) demonstrates experimental adjustments and sends only on input. See the [API reference](API_REFERENCE.md) for timing limits.

## Troubleshooting and safe use

Check [Troubleshooting](TROUBLESHOOTING.md) for wiring, dependency, build, timing, and reception issues. A true result means the transmitter completed the local schedule. A false result after sending started can still mean the heater received one or more frames. Observe the heater directly before sending a command again.

Keep tests supervised, retain the heater's thermal protection and physical safeguards, and leave the heater idle during setup and reset. Keep calls to the blocking API in normal application code and serialize use of the shared Arduino-IRremote transmitter. See [Validation](VALIDATION.md) for playback results and further measurements.
