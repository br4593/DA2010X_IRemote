# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the project follows [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- Initial 0.1.0 implementation of all seven DA2010X button commands with configurable raw IR timing and repetition.
- Arduino-IRremote backend, interactive Arduino examples, and PlatformIO board targets.
- Desktop protocol and transmission tests, CI configuration, and experimental hardware validation guidance.
- ESP32 Dev Module bench project with BasicControl and AllCommands environments.

### Changed

- Record confirmed heater playback for all seven commands.

### Fixed

- Restore startup messages and report transmission errors in BasicControl. Enter `h` to see initialization status again.
- Reconfigure ESP32 hardware PWM for every frame so repeated sends work with IRremote versions that cache the carrier configuration.
