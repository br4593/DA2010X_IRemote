# DaewooDA2010X

An experimental Arduino C++ library that sends the seven button commands of the Daewoo DA2010X heater remote over infrared.

- **Boards:** Arduino Uno R3, classic ATmega328P Nano, ESP32 Dev Module, ESP32-C3-DevKitM-1, and ESP32-S3-DevKitC-1.
- **Status:** version `0.1.0`. All seven commands worked on a DA2010X heater in playback testing. The 38 kHz carrier is assumed, and the minimum reliable frame count is unknown. See [Validation](docs/VALIDATION.md).
- **Dependency:** Arduino-IRremote 4.4.1.

## Install

**PlatformIO.** Add the library to `lib_deps`. It installs IRremote as a dependency.

```ini
lib_deps = https://github.com/br4593/DA2010X_IRemote.git
```

**Arduino IDE.** Install **IRremote 4.4.1** in Library Manager. Download this repository as a ZIP, then choose **Sketch → Include Library → Add .ZIP Library**.

## Quick start

1. Connect a current-limited IR LED through a low-side driver to D4 on AVR boards or GPIO4 on ESP32 boards. Follow [Hardware](docs/HARDWARE.md) for wiring and current calculations.
2. Open and upload [BasicControl](examples/BasicControl/BasicControl.ino).
3. Open Serial Monitor at 115200 baud with **Newline** or **Carriage return** enabled.
4. Enter `h` to show status. Under direct supervision, enter `p` to send Power.

The sketches send nothing at startup and accept one key per line.

| Example | Shows |
| --- | --- |
| [BasicControl](examples/BasicControl/BasicControl.ino) | Power, status, and error reporting |
| [AllCommands](examples/AllCommands/AllCommands.ino) | One key for each of the seven commands |
| [SerialControl](examples/SerialControl/SerialControl.ino) | A menu with an adjustable frame count |
| [CustomConfiguration](examples/CustomConfiguration/CustomConfiguration.ino) | Experimental carrier and timing settings |

## Use the library

```cpp
#include <Arduino.h>
#include <daewoo_da2010x.h>

da2010x::DaewooDA2010X g_objHeater;

// Call once from setup(). This sends nothing.
bool StartHeaterRemote() { return g_objHeater.Begin(4); }

// Call only in response to explicit user input.
bool PressPower() { return g_objHeater.Power(); }
```

| Button | Helper | Physical frame |
| --- | --- | --- |
| Power | `Power()` | `0xD81` |
| Rotation | `Rotation()` | `0xD82` |
| Temperature Up | `TempUp()` | `0xD84` |
| Temperature Down | `TempDown()` | `0xDA0` |
| Heat Level | `HeatLevel()` | `0xD88` |
| Timer | `Timer()` | `0xD90` |
| Animation | `Animation()` | `0xDBF` |

Each call blocks for about 82 ms with the default three frames. See the [API reference](docs/API_REFERENCE.md) for configuration and errors.

## Before you rely on it

- **There is no feedback.** A true result means local transmission completed. The heater's response is unknown.
- **Do not retry automatically.** A false result can follow frames that already went out, and Power, Rotation, and Animation may toggle state.
- **Supervise the heater** during tests and keep its physical safeguards and thermal protection in place.
- **On ESP32 core 2.x**, keep other PWM outputs off LEDC channels 0 and 1. See [ESP32 PWM channels](docs/ARCHITECTURE.md#esp32-pwm-channels).

## Documentation

- **Using it:** [User manual](docs/USER_MANUAL.md), [API reference](docs/API_REFERENCE.md), [Hardware](docs/HARDWARE.md), [Troubleshooting](docs/TROUBLESHOOTING.md)
- **How it works:** [Protocol](docs/PROTOCOL.md), [Architecture and roadmap](docs/ARCHITECTURE.md), [Validation](docs/VALIDATION.md)
- **Developing it:** [Contributing](CONTRIBUTING.md), [Coding standard](docs/CODING_STANDARD.md), [Changelog](CHANGELOG.md)

## Repository layout

| Path | Contents |
| --- | --- |
| `src/` | Library sources |
| `examples/` | Arduino sketches |
| `tests/` | Desktop tests, which need no hardware |
| `docs/` | Guides and reference |
| `extras/platformio/` | Selects which sketch `pio run` builds in this checkout |

## License

See [LICENSE](LICENSE) for the proposed MIT terms, subject to repository-owner approval.
