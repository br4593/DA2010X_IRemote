# DaewooDA2010X

Experimental Arduino C++ library for transmitting the seven button commands of the Daewoo DA2010X heater. Version `0.1.0` generates the reverse-engineered 12-bit IR waveform with Arduino-IRremote 4.4.1. It supports configurable carrier frequency, repeat count, and symbol timings.

Build targets include Arduino Uno R3, classic ATmega328P Nano, ESP32 Dev Module, ESP32-C3-DevKitM-1, and ESP32-S3-DevKitC-1. Physical heater playback remains unverified. The default 38 kHz carrier is provisional, and the minimum reliable frame count is unknown.

## Install

- **Arduino IDE** — Install **IRremote 4.4.1** in Library Manager. ZIP the `DaewooDA2010X` folder with `library.properties` and `src/` at its root, then choose **Sketch → Include Library → Add .ZIP Library**.
- **PlatformIO** — Copy the library into your project's `lib/DaewooDA2010X/` directory, then add `z3t0/IRremote@4.4.1` to `lib_deps`. To build this repository directly, run `pio run` or use `pio run -e uno` for a single board.

## Quick start

Connect a current-limited IR LED and low-side driver to D4 on the AVR boards or GPIO4 on the ESP32 development boards listed above. Follow [Hardware](docs/HARDWARE.md) for pin selection, wiring, and current calculations.

Open **File → Examples → DaewooDA2010X → BasicControl**, upload it, and open Serial Monitor at 115200 baud. Enter `p` under direct supervision to send Power. Initialization leaves the LED idle.

```cpp
#include <Arduino.h>
#include <daewoo_da2010x.h>

da2010x::DaewooDA2010X heater;

void setup() {
  Serial.begin(115200);
  if (heater.Begin(4)) {
    Serial.println("Enter p to send Power.");
  } else {
    Serial.println("Initialization failed.");
  }
}

void loop() {
  if (heater.IsInitialized() && Serial.available() > 0 &&
      Serial.read() == 'p') {
    if (!heater.Power()) {
      Serial.println("Transmission failed.");
    }
  }
}
```

A successful call reports local transmission. Whether the heater received or acted on the command is unknown.

## Commands

| Button | Helper | Physical frame |
| --- | --- | --- |
| Power | `Power()` | `0xD81` |
| Rotation | `Rotation()` | `0xD82` |
| Temperature Up | `TempUp()` | `0xD84` |
| Temperature Down | `TempDown()` | `0xDA0` |
| Sun | `Sun()` | `0xD88` |
| Timer | `Timer()` | `0xD90` |
| Animation | `Animation()` | `0xDBF` |

## Documentation

- [User manual](docs/USER_MANUAL.md) and [API reference](docs/API_REFERENCE.md)
- [Protocol and evidence](docs/PROTOCOL.md) and [validation procedure](docs/VALIDATION.md)
- [Hardware](docs/HARDWARE.md) and [troubleshooting](docs/TROUBLESHOOTING.md)
- [Architecture and roadmap](docs/ARCHITECTURE.md) and [coding standard](docs/CODING_STANDARD.md)

See [Contributing](CONTRIBUTING.md) for build, test, and review instructions. See [LICENSE](LICENSE) for the proposed MIT terms, subject to repository-owner approval.
