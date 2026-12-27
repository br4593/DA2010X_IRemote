# Project: Daewoo DA2010X Arduino IR Library

## 1. Objective

Implement a professional, maintainable C++ library named `DaewooDA2010X` for controlling the Daewoo DA2010X heater through infrared transmission.

The library must support:

- Arduino Uno and Nano
- ESP32
- ESP32-C3
- ESP32-S3
- Arduino IDE
- PlatformIO

Use Arduino-IRremote as the initial transmission backend.

Follow the Google C++ Style Guide throughout the project, subject to explicitly documented embedded-platform compatibility exceptions.

The protocol was reverse-engineered before transmitter playback testing. See [Validation](docs/VALIDATION.md) for current playback results.

Implement actual repository files, not just a design proposal.

## 2. Coding standard — mandatory

Follow the official Google C++ Style Guide:

https://google.github.io/styleguide/cppguide.html

Apply this standard to all library source code, headers, examples and tests.

### Naming conventions

| Element | Convention | Example |
|---|---|---|
| Class | PascalCase | `DaewooDA2010X` |
| Struct | PascalCase | `ProtocolConfig` |
| Enum type | PascalCase | `Command` |
| Enum value | kPascalCase | `Command::kPower` |
| Function | PascalCase | `GenerateWaveform()` |
| Variable | snake_case | `frame_count` |
| Function parameter | snake_case | `tx_pin` |
| Class data member | snake_case_ | `tx_pin_` |
| Struct data member | snake_case | `carrier_khz` |
| Constant | kPascalCase | `kFramePeriodUs` |
| Namespace | Lowercase | `da2010x` |
| Filename | snake_case | `da2010x_protocol.h` |
| Macro | UPPER_SNAKE_CASE | `DA2010X_DEBUG` |

Do not use Hungarian notation.

Do not use arbitrary abbreviations.

Use descriptive names that convey purpose and measurement units where relevant.

Examples:

```cpp
uint32_t frame_period_us;
uint8_t frame_count;
uint16_t mark_duration_us;
bool initialized_;
```

### Formatting

- Two spaces per indentation level.
- No tabs.
- Target a maximum line length of 80 characters.
- Use Google brace placement.
- Use consistent whitespace.
- Use braces for control statements.
- Place pointer and reference symbols consistently with Google formatting.
- Add namespace-closing comments.
- Avoid unnecessary blank lines.
- Keep functions focused and reasonably short.

Example:

```cpp
namespace da2010x {

bool IsValidCommand(Command command) {
  switch (command) {
    case Command::kPower:
    case Command::kRotation:
    case Command::kTempUp:
    case Command::kTempDown:
    case Command::kHeatLevel:
    case Command::kTimer:
    case Command::kAnimation:
      return true;

    default:
      return false;
  }
}

}  // namespace da2010x
```

### Header files

Use conventional include guards.

```cpp
#ifndef DA2010X_SRC_DA2010X_PROTOCOL_H_
#define DA2010X_SRC_DA2010X_PROTOCOL_H_

// Header declarations.

#endif  // DA2010X_SRC_DA2010X_PROTOCOL_H_
```

Do not rely exclusively on `#pragma once`.

Headers must be self-contained.

Include required dependencies explicitly.

Avoid global `using namespace` declarations, particularly in headers.

### Include ordering

Use the following grouping where applicable:

1. Corresponding header.
2. C standard library headers.
3. C++ standard library headers.
4. Third-party library headers.
5. Project headers.

Separate groups with blank lines.

### Comments

Use clear technical English.

Explain design intent, constraints and non-obvious behavior rather than restating code.

Document all public interfaces using Doxygen-compatible comments.

Example:

```cpp
/**
 * Transmits a command using the configured frame count.
 *
 * @param command Command to transmit.
 * @return True if waveform transmission completed.
 *
 * Successful transmission does not indicate that the
 * heater received or executed the command.
 */
bool Send(Command command);
```

### Embedded compatibility exceptions

The official Google guide targets modern C++ environments. This project must also support resource-constrained Arduino toolchains.

Therefore:

- Use portable C++11-compatible constructs for embedded source code.
- Use `.cpp` instead of Google's usual `.cc` extension where appropriate for Arduino tooling.
- Preserve Arduino-required `setup()` and `loop()` function names.
- Preserve third-party API names.
- Avoid introducing Abseil or unnecessary desktop dependencies.

Document these exceptions in `docs/CODING_STANDARD.md`.

## 3. Repository structure

Create the following repository:

```text
DaewooDA2010X/
+-- .github/
|   +-- workflows/
|   |   +-- ci.yml
|   |   +-- lint.yml
|   +-- ISSUE_TEMPLATE/
|   |   +-- bug_report.md
|   +-- pull_request_template.md
+-- src/
|   +-- daewoo_da2010x.h
|   +-- daewoo_da2010x.cpp
|   +-- da2010x_protocol.h
|   +-- da2010x_protocol.cpp
|   +-- transmission_backend.h
|   +-- irremote_backend.h
|   +-- irremote_backend.cpp
+-- examples/
|   +-- BasicControl/
|   |   +-- BasicControl.ino
|   +-- AllCommands/
|   |   +-- AllCommands.ino
|   +-- SerialControl/
|   |   +-- SerialControl.ino
|   +-- CustomConfiguration/
|       +-- CustomConfiguration.ino
+-- tests/
|   +-- protocol_test.cpp
|   +-- timing_test.cpp
|   +-- configuration_test.cpp
|   +-- transmission_test.cpp
|   +-- fake_transmission_backend.h
+-- docs/
|   +-- USER_MANUAL.md
|   +-- API_REFERENCE.md
|   +-- PROTOCOL.md
|   +-- HARDWARE.md
|   +-- ARCHITECTURE.md
|   +-- CODING_STANDARD.md
|   +-- VALIDATION.md
|   +-- TROUBLESHOOTING.md
+-- .clang-format
+-- .clang-tidy
+-- .editorconfig
+-- .gitignore
+-- AGENTS.md
+-- CMakeLists.txt
+-- platformio.ini
+-- library.properties
+-- library.json
+-- keywords.txt
+-- CONTRIBUTING.md
+-- CHANGELOG.md
+-- LICENSE
+-- README.md
```

Inspect the existing working directory before creating files.

Preserve existing user work.

Initialize a local Git repository if necessary.

Do not create or push a remote repository without explicit authorization.

Use semantic versioning, initially `0.1.0`.

Use MIT as the proposed license, subject to repository-owner approval.

Do not invent author identities or repository URLs.

## 4. Protocol specification

Original project reference:

https://chatgpt.com/space/page_8501764ddd7c8191ab9405ba74475ef4

The specification below is sufficient for experimental implementation without accessing the original Page.

### Frame structure

The physical waveform contains 12 burst symbols.

```text
110110 CCCCCC
Prefix Command
```

- Prefix: `0b110110`
- Prefix hexadecimal: `0x36`
- Prefix length: 6 bits
- Command length: 6 bits
- Frame length: 12 bits
- Transmission order: MSB first
- Nominal carrier: 38 kHz
- Encoding: Pulse-width encoding with approximately constant non-final symbol duration

The carrier frequency is assumed, not measured.

Encode the waveform using:

```cpp
frame = (prefix << 6) | command;
```

### Command enumeration

```cpp
namespace da2010x {

enum class Command : uint8_t {
  kPower = 0x01,
  kRotation = 0x02,
  kTempUp = 0x04,
  kHeatLevel = 0x08,
  kTimer = 0x10,
  kTempDown = 0x20,
  kAnimation = 0x3F,
};

}  // namespace da2010x
```

### Command table

| Command | Field | Frame | Binary |
|---|---|---|---|
| Power | 0x01 | 0xD81 | 110110000001 |
| Rotation | 0x02 | 0xD82 | 110110000010 |
| TempUp | 0x04 | 0xD84 | 110110000100 |
| Heat Level | 0x08 | 0xD88 | 110110001000 |
| Timer | 0x10 | 0xD90 | 110110010000 |
| TempDown | 0x20 | 0xDA0 | 110110100000 |
| Animation | 0x3F | 0xDBF | 110110111111 |

The six ordinary commands use one-hot encoding.

Animation sets all six command bits.

### Protocol constants

```cpp
namespace da2010x {

constexpr uint16_t kPrefix = 0x36;
constexpr uint8_t kFrameBits = 12;
constexpr uint8_t kCommandBits = 6;

constexpr uint8_t kCarrierKhz = 38;
constexpr uint8_t kDefaultFrameCount = 3;

constexpr uint16_t kLongMarkUs = 1300;
constexpr uint16_t kShortMarkUs = 450;

constexpr uint16_t kShortSpaceUs = 400;
constexpr uint16_t kLongSpaceUs = 1250;

constexpr uint32_t kFramePeriodUs = 27200;
constexpr uint8_t kRawTimingCount = 23;

}  // namespace da2010x
```

### Symbol timing

All durations are in microseconds.

| Symbol | Mark | Space |
|---|---:|---:|
| Logical 1 | 1300 | 400 |
| Logical 0 | 450 | 1250 |

Each non-final symbol occupies approximately 1700 microseconds.

### Frame timing

```text
First 11 symbols:       18700 us

Final logical 1:
  Mark:                  1300 us
  Trailing silence:      7200 us

Final logical 0:
  Mark:                   450 us
  Trailing silence:      8050 us

Nominal frame period:   27200 us
```

Generate exactly 23 alternating mark and space durations:

- 11 mark-space pairs.
- One final mark.

Handle the trailing silence separately.

Do not append an ordinary intra-symbol space after the final mark.

Repeated frames must preserve the nominal start-to-start period.

Calculate trailing silence from the frame period and actual configured waveform duration.

Account for software and backend overhead.

Use rollover-safe timing arithmetic.

### Arduino-IRremote decoder distinction

The generic decoder reports a separate 10-bit representation.

| Command | Decoder HEX |
|---|---|
| Power | 0x3F2, derived |
| Rotation | 0x1F2 |
| TempUp | 0x2F2 |
| Heat Level | 0x372 |
| Timer | 0x3B2 |
| TempDown | 0x3D2 |
| Animation | 0x012 |

Do not transmit these values directly.

The 32-bit values reported for UNKNOWN protocols are hashes, not physical command frames.

Always generate the actual 12-symbol waveform.

## 5. Software architecture

Separate protocol logic, application-facing interfaces and hardware-dependent transmission.

```text
Application
    |
DaewooDA2010X
    |
Protocol encoder and waveform generator
    |
Transmission backend interface
    |
Arduino-IRremote backend
    |
Arduino / ESP32 GPIO
```

### Protocol layer

Files:

- `da2010x_protocol.h`
- `da2010x_protocol.cpp`

Responsibilities:

- Protocol constants.
- Command validation.
- Frame encoding.
- Raw waveform generation.
- Frame duration calculation.
- Trailing silence calculation.
- Configuration validation.

The protocol layer must not depend on Arduino, ESP32 or Arduino-IRremote.

It must compile independently with a desktop C++ compiler.

Prefer namespace-level functions for stateless protocol operations rather than unnecessary classes.

### Public API layer

Files:

- `daewoo_da2010x.h`
- `daewoo_da2010x.cpp`

Responsibilities:

- Initialization.
- Configuration management.
- Command transmission.
- Public convenience methods.
- Error reporting.

### Transmission backend

Files:

- `transmission_backend.h`
- `irremote_backend.h`
- `irremote_backend.cpp`

Responsibilities:

- Hardware abstraction.
- GPIO initialization.
- Carrier configuration.
- Raw waveform transmission.
- Repeated frame scheduling.

Provide a lightweight injection mechanism for desktop testing with a fake backend.

Avoid unnecessary dynamic allocation.

Verify the actual Arduino-IRremote API against the selected dependency version.

Do not assume the third-party library supports multiple independent transmitter instances. Document shared hardware and global-state limitations.

## 6. Public API

Use the following proposed Google-style public interface.

```cpp
namespace da2010x {

class DaewooDA2010X {
 public:
  DaewooDA2010X();

  bool Begin(uint8_t tx_pin);

  bool Send(Command command);
  bool Send(Command command, uint8_t frame_count);

  bool Power();
  bool Rotation();
  bool TempUp();
  bool TempDown();
  bool HeatLevel();
  bool Timer();
  bool Animation();

  bool SetFrameCount(uint8_t frame_count);
  uint8_t GetFrameCount() const;

  bool SetCarrierFrequency(uint8_t carrier_khz);
  uint8_t GetCarrierFrequency() const;

  bool IsInitialized() const;

 private:
  uint8_t tx_pin_;
  uint8_t frame_count_;
  uint8_t carrier_khz_;
  bool initialized_;
};

}  // namespace da2010x
```

This interface is a starting design. Refine it where necessary while preserving Google-style naming and a simple user experience.

Initialize every class data member explicitly.

Add appropriate configuration and error-reporting methods.

Document the meaning of every return value.

Successful transmission does not imply that the heater received or executed the command.

### Configuration structure

```cpp
struct ProtocolConfig {
  uint8_t carrier_khz = kCarrierKhz;
  uint8_t frame_count = kDefaultFrameCount;

  uint16_t long_mark_us = kLongMarkUs;
  uint16_t short_mark_us = kShortMarkUs;

  uint16_t short_space_us = kShortSpaceUs;
  uint16_t long_space_us = kLongSpaceUs;

  uint32_t frame_period_us = kFramePeriodUs;
};
```

Validate configuration before accepting it.

Reject:

- Zero frame counts.
- Unsupported commands.
- Invalid carrier frequencies.
- Zero or invalid durations.
- Timing combinations that cause overflow.
- Frame periods shorter than the waveform.
- Excessive transmission durations.

Determine and document supported configuration limits.

### Error reporting

Use a strongly typed error enumeration.

Example:

```cpp
enum class Error {
  kNone,
  kNotInitialized,
  kInvalidCommand,
  kInvalidFrameCount,
  kInvalidConfiguration,
  kBackendFailure,
  kTimingOverrun,
};
```

Only report backend failures when they are actually observable.

Do not invent hardware acknowledgment.

### Frame count

Frame count is the total number of complete IR frames sent for one logical button press.

Use three frames as a provisional default.

The minimum reliable frame count is unknown.

Keep this parameter configurable.

Establish a reasonable maximum.

Clearly document the blocking duration of transmission.

## 7. Embedded programming requirements

- No unnecessary heap allocation.
- No exceptions required.
- No RTTI dependency.
- No recursive algorithms.
- Use fixed-width integer types.
- Use fixed-size waveform buffers.
- Use const correctness.
- Use `constexpr` where practical.
- Avoid unnecessary templates.
- Avoid unnecessary global state.
- Avoid STL containers in the embedded transmission path.
- Prefer ordinary functions and composition over excessive abstraction.
- Keep hardware-specific logic isolated.
- No implicit transmission during initialization.
- No automatic periodic transmission.
- No Serial logging unless enabled explicitly.

A blocking API is acceptable for version 0.1.0.

Do not claim thread safety.

Document that transmission should not be called from interrupt handlers or timing-critical real-time tasks.

Keep the architecture extensible for a future ESP32 RMT backend.

## 8. Device state and safety

The heater uses one-way IR communication.

Do not assume knowledge of its current state.

Power, Rotation and Animation may be toggle commands.

Do not implement unsupported absolute-state methods such as:

```cpp
SetPower(true);
SetTemperature(25);
```

The available protocol recordings establish button commands, not absolute-state commands.

Never automatically energize the heater during initialization, reset or example startup.

Examples must require explicit user interaction before transmitting.

Test the heater under direct supervision.

Do not bypass physical safety or thermal-protection mechanisms.

## 9. Arduino examples

### BasicControl

Demonstrate initialization and explicit user-triggered command transmission.

Example usage:

```cpp
#include <daewoo_da2010x.h>

da2010x::DaewooDA2010X heater;

void setup() {
  Serial.begin(115200);

  if (!heater.Begin(4)) {
    Serial.println("Initialization failed.");
    return;
  }

  heater.SetFrameCount(3);
  Serial.println("Enter p to transmit Power.");
}

void loop() {
  if (Serial.available() > 0) {
    const char input = Serial.read();

    if (input == 'p') {
      if (!heater.Power()) {
        Serial.println("Transmission failed.");
      }
    }
  }
}
```

Use board-appropriate GPIO values and document their selection.

### AllCommands

Demonstrate:

```cpp
heater.Power();
heater.Rotation();
heater.TempUp();
heater.TempDown();
heater.HeatLevel();
heater.Timer();
heater.Animation();
```

Do not automatically execute this sequence against a connected heater.

### SerialControl

Create an interactive serial menu:

```text
Daewoo DA2010X IR Controller

1 - Power
2 - Rotation
3 - Temperature Up
4 - Temperature Down
5 - Heat Level
6 - Timer
7 - Animation

r - Configure frame count
h - Show help
```

Transmit only after valid explicit input.

### CustomConfiguration

Demonstrate changing carrier frequency, frame count and waveform timings.

Explain that timing adjustments are experimental.

## 10. Build system and installation

Create valid Arduino and PlatformIO library metadata.

Include:

- Library name.
- Version.
- Description.
- Supported architectures.
- Arduino-IRremote dependency.
- Public header.
- License.
- Repository URL when available.

Support Arduino IDE ZIP installation.

Provide PlatformIO local-library installation instructions.

Configure representative embedded builds for:

- Arduino Uno
- ESP32
- ESP32-C3
- ESP32-S3

Verify actual board identifiers and dependency versions.

Create a desktop CMake build for the hardware-independent protocol and automated tests.

Report build failures honestly.

Do not claim physical compatibility based solely on successful compilation.

## 11. Formatting and static analysis

### clang-format

Create `.clang-format`:

```yaml
BasedOnStyle: Google
Language: Cpp
IndentWidth: 2
ColumnLimit: 80
UseTab: Never
```

Apply formatting to source files, headers, examples and tests.

Configure CI to reject formatting violations.

### clang-tidy

Create an appropriate `.clang-tidy` configuration.

Enable relevant checks from:

- `bugprone-*`
- `performance-*`
- `readability-*`
- `google-*`
- `clang-analyzer-*`

Select and configure checks suitable for embedded C++.

Configure identifier naming checks where practical.

Avoid checks that unnecessarily require newer language standards or conflict with the selected Arduino toolchains.

Apply static analysis primarily to portable project code.

Exclude third-party dependencies and generated code.

### EditorConfig

Create `.editorconfig` to enforce:

- UTF-8.
- LF line endings.
- Two-space indentation for C++.
- Final newline.
- Removal of trailing whitespace.

Enable compiler warnings for project-owned code.

Use appropriate warnings such as:

```text
-Wall
-Wextra
-Wpedantic
```

Treat warnings as errors for desktop project code where practical.

Avoid imposing incompatible warning policies on third-party Arduino dependencies.

## 12. Documentation

### README.md

Create a professional GitHub landing page including:

- Project overview.
- Supported hardware.
- Experimental status.
- Features.
- Installation instructions.
- Hardware requirements.
- Quick-start example.
- Command table.
- Links to documentation.
- Validation status.
- Contribution instructions.
- License.

Do not create fake CI badges.

### docs/USER_MANUAL.md

Create a complete user manual covering:

1. Introduction.
2. Supported heater and remote.
3. Hardware requirements.
4. Arduino IDE installation.
5. PlatformIO installation.
6. IR transmitter wiring.
7. First application.
8. Sending commands.
9. Configuring frame count.
10. Configuring carrier frequency.
11. Advanced configuration.
12. Troubleshooting.
13. Safety.
14. Known limitations.

Include copyable working examples using the final public API.

### docs/API_REFERENCE.md

Document every public:

- Class.
- Struct.
- Enum.
- Constant.
- Function.
- Method.
- Error value.

For each method document:

- Signature.
- Purpose.
- Parameters.
- Measurement units.
- Valid ranges.
- Return values.
- Defaults.
- Preconditions.
- Error conditions.
- Blocking behavior.
- Usage examples.

Generate Doxygen-compatible source comments.

Ensure documentation matches the implemented API exactly.

### docs/PROTOCOL.md

Document:

- Physical frame representation.
- Fixed prefix.
- Command field.
- One-hot encoding.
- Complete command table.
- Transmission order.
- Carrier modulation.
- Mark and space timings.
- Frame repetition.
- Raw timing generation.
- Generic decoder representation.
- UNKNOWN hash behavior.
- Measured versus reconstructed evidence.

Include readable waveform diagrams.

### docs/HARDWARE.md

Provide Arduino and ESP32 wiring examples.

Cover:

- IR LED.
- Current-limiting resistor.
- Transistor or logic-level MOSFET driver.
- Common ground.
- 3.3 V and 5 V logic.
- GPIO selection.
- IR receiver connections for validation.

Provide an example low-side transistor driver.

Calculate example resistor values using explicitly stated assumptions.

Require users to verify actual component electrical ratings.

### docs/ARCHITECTURE.md

Document:

- Layered architecture.
- Public API.
- Protocol encoding.
- Waveform generation.
- Transmission backend.
- Configuration management.
- Error handling.
- Testing strategy.
- Future extension points.

Include component and sequence diagrams.

### docs/CODING_STANDARD.md

Document the Google C++ Style Guide requirements.

Include:

- Naming conventions.
- Formatting rules.
- Include ordering.
- Header guards.
- Comment conventions.
- Public API design.
- Embedded-platform exceptions.
- clang-format usage.
- clang-tidy usage.
- Code review checklist.

### docs/VALIDATION.md

Use the following matrix as the baseline for the validation record. Keep current playback results in [Validation](docs/VALIDATION.md).

| Command | Evidence | Physical playback |
|---|---|---|
| Power | Measured | Not tested |
| Rotation | Reconstructed | Not tested |
| TempUp | Reconstructed | Not tested |
| Heat Level | Measured | Not tested |
| Timer | Reconstructed | Not tested |
| TempDown | Reconstructed | Not tested |
| Animation | Measured | Not tested |

Explicitly document:

- 38 kHz carrier is assumed.
- Minimum reliable frame count is unknown.
- Four commands have reconstructed final-mark timing.
- Record which commands have verified physical playback and the available test conditions.

Provide instructions for comparing the original remote waveform against the generated waveform using an IR receiver, logic analyzer or oscilloscope.

Never mark unperformed hardware tests as passed.

### docs/TROUBLESHOOTING.md

Cover:

- No IR output.
- Incorrect GPIO.
- LED polarity.
- Insufficient transmission distance.
- Incorrect carrier frequency.
- Unresponsive heater.
- Multiple actions from one transmission.
- Incorrect frame count.
- Incorrect waveform timing.
- Compiler errors.
- Dependency incompatibility.

## 13. Unit testing

Use GoogleTest for desktop tests.

Keep GoogleTest entirely outside the embedded build.

Use Google-style test names and appropriate test fixtures.

Example:

```cpp
TEST(ProtocolTest, EncodesPowerCommand) {
  EXPECT_EQ(Encode(Command::kPower), 0xD81);
}
```

Test all seven commands against independently defined expected values.

```cpp
EXPECT_EQ(Encode(Command::kPower), 0xD81);
EXPECT_EQ(Encode(Command::kRotation), 0xD82);
EXPECT_EQ(Encode(Command::kTempUp), 0xD84);
EXPECT_EQ(Encode(Command::kHeatLevel), 0xD88);
EXPECT_EQ(Encode(Command::kTimer), 0xD90);
EXPECT_EQ(Encode(Command::kTempDown), 0xDA0);
EXPECT_EQ(Encode(Command::kAnimation), 0xDBF);
```

### Protocol tests

Verify:

- Prefix correctness.
- Command encoding.
- Invalid command rejection.
- Physical transmission order.
- Complete waveform contents.
- Raw waveform length.
- Correct mark and space selection.
- Final mark handling.
- Trailing silence.
- Frame duration.
- Integer boundary conditions.

Expected nominal values:

```text
Power:
  Raw timing count:       23
  Raw duration:        20000 us
  Trailing silence:     7200 us
  Frame period:        27200 us

Heat Level:
  Raw timing count:       23
  Raw duration:        19150 us
  Trailing silence:     8050 us
  Frame period:        27200 us
```

### Configuration tests

Verify:

- Default values.
- Invalid frame counts.
- Invalid duration values.
- Unsupported carrier configurations.
- Timing overflow prevention.
- Frame-period validation.
- Preservation of previous valid settings after rejected changes.

### Transmission tests

Use a fake or mock backend and controllable time source where appropriate.

Verify:

- Initialization behavior.
- No transmission before initialization.
- Correct carrier selection.
- Correct waveform passed to the backend.
- Correct frame count.
- Frame start-to-start scheduling.
- Timing rollover handling.
- Timing overrun handling.
- Invalid command rejection.
- No unintended transmissions.

Use CMake and CTest.

Pin or otherwise reproducibly specify the GoogleTest dependency.

Run all available tests and report actual results.

## 14. Continuous integration

Create GitHub Actions workflows that:

1. Check Google-style formatting.
2. Run applicable static analysis.
3. Compile the desktop protocol layer.
4. Execute GoogleTest unit tests.
5. Compile representative Arduino examples.
6. Compile representative ESP32 examples.
7. Report failures clearly.

Use Arduino CLI or PlatformIO for embedded compilation.

CI must not require physical hardware.

Separate automated verification from real hardware validation.

## 15. Git workflow

Use Conventional Commits where practical.

Suggested implementation sequence:

```text
chore: initialize repository and coding standards
feat: implement DA2010X protocol encoder
test: add GoogleTest protocol coverage
feat: implement transmission backend
feat: implement public heater control API
test: add transmission and configuration tests
feat: add Arduino examples
docs: add user manual and API reference
ci: configure formatting and build checks
```

Do not fabricate commit hashes or successful commits.

If Git identity is not configured, report the blocker rather than inventing an identity.

Create a suitable `.gitignore`.

Maintain `CHANGELOG.md` using Keep a Changelog conventions.

## 16. AGENTS.md

Create persistent repository instructions for future Codex sessions.

The file must establish the Google C++ Style Guide as the mandatory project coding standard.

Include:

- Project purpose.
- Repository structure.
- Software architecture.
- Naming conventions.
- Formatting requirements.
- Embedded C++ restrictions.
- Build commands.
- Test commands.
- Git conventions.
- Documentation requirements.
- Protocol constraints.
- Safety requirements.

Future agents must:

- Follow Google-style naming and formatting.
- Run formatting and applicable tests before completing changes.
- Preserve hardware-independent protocol logic.
- Avoid unnecessary heap allocation.
- Update documentation when changing the API.
- Add tests for new behavior.
- Never modify protocol constants without supporting evidence.
- Never confuse decoder values with physical frames.
- Never assume heater state.
- Never claim hardware validation without evidence.
- Preserve existing user changes.
- Document compatibility exceptions.

## 17. Future roadmap

Document but do not unnecessarily implement:

- Native ESP32 RMT backend.
- IR receiver and decoder.
- ESPHome integration.
- Home Assistant integration.
- MQTT support.
- FreeRTOS integration.
- Non-blocking transmission.
- Transmission queue.
- Support for additional verified models.

## 18. Acceptance criteria

The implementation is complete when:

- The repository structure exists.
- Google-style conventions are consistently applied.
- Formatting configuration is provided.
- All seven commands encode correctly.
- Waveform generation is algorithmic.
- The protocol layer is independently testable.
- The public API is implemented.
- The Arduino-IRremote backend is implemented.
- GoogleTest unit tests are provided.
- Available tests have been executed.
- Embedded builds have been attempted.
- Installation metadata is valid.
- All examples are provided.
- User manual and API reference are complete.
- Protocol uncertainties are documented.
- Logical Git commits are created where possible.
- No unsupported hardware claims are made.

## 19. Execution instructions

Inspect the working directory and existing repository first.

Then implement the project in the following order:

1. Repository structure and coding standards.
2. Protocol layer.
3. Protocol unit tests.
4. Transmission backend.
5. Public API.
6. Transmission and configuration tests.
7. Arduino examples.
8. Documentation.
9. Build system.
10. Formatting and static analysis.
11. Continuous integration.
12. Final review.
13. Local Git commits.

Make ordinary implementation decisions independently.

If a toolchain or dependency is unavailable, continue implementing remaining components and document the blocker.

At completion, report:

- Final repository tree.
- Architecture summary.
- Public API.
- Coding standard compliance.
- Unit test results.
- Compilation results per target.
- Static analysis results.
- Known limitations.
- Git commit summary.
- Installation instructions.
- Physical validation instructions.

The result must be a professional, maintainable embedded C++ library following Google coding conventions and ready for supervised experimental hardware validation.
