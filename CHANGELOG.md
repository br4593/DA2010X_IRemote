# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the project follows [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- Initial 0.1.0 implementation of all seven DA2010X button commands with configurable raw IR timing and repetition.
- Arduino-IRremote backend, interactive Arduino examples, and PlatformIO board targets.
- Desktop protocol and transmission tests, CI configuration, and experimental hardware validation guidance.
- `esp32-all-commands` PlatformIO environment for bench tests on an ESP32 Dev Module.

### Changed

- **Breaking:** Rename variables to Hungarian notation, including the public fields of `ProtocolConfig` and `Waveform`. For example, use `u8CarrierKhz` in place of `carrier_khz` and `u32FramePeriodUs` in place of `frame_period_us`. Types, functions, constants, and behavior are unchanged. See the [API reference](docs/API_REFERENCE.md) for the field names.
- **Breaking:** Rename the Sun command to Heat Level. Use `Command::kHeatLevel` and `HeatLevel()` in place of `Command::kSun` and `Sun()`. The IR frame `0xD88` is unchanged. AllCommands and CustomConfiguration now use the `l` key for it.
- Record confirmed heater playback for all seven commands.
- Require at least 1000 µs of trailing silence after the longest command. Shorter frame periods are now rejected.
- Require one key per line, ended by a newline or carriage return, in all example sketches.
- Document the LEDC channels used on ESP32 and how to change them.

### Fixed

- Restore startup messages and report transmission errors in BasicControl. Enter `h` to see initialization status again.
- Reconfigure ESP32 hardware PWM for every frame so repeated sends work with IRremote versions that cache the carrier configuration.
- Prevent words typed into BasicControl, AllCommands, and CustomConfiguration from sending commands.
- Report success when only the silence after the final frame ends late.
