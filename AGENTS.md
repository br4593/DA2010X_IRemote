# DaewooDA2010X repository instructions

## Purpose and scope

Build `DaewooDA2010X`, an experimental C++ library for sending button commands to the Daewoo DA2010X heater over infrared. Target Arduino Uno and Nano, ESP32, ESP32-C3, and ESP32-S3 with Arduino IDE and PlatformIO support. Use Arduino-IRremote for the initial backend. Start at version `0.1.0` and follow semantic versioning.

Use the roadmap in `docs/ARCHITECTURE.md` to document future work and keep implementation within the requested scope.

## Repository layout and architecture

- `src/da2010x_protocol.{h,cpp}` holds command validation, encoding, waveform generation, and configuration and duration calculations. Keep it independently compilable as C++11 with a desktop compiler and free of Arduino, ESP32, and Arduino-IRremote dependencies.
- `src/daewoo_da2010x.{h,cpp}` exposes initialization, configuration, command helpers, and typed errors. Validate configuration before storing it and preserve the previous settings on rejection. Report only observable failures. A successful send reports local transmission completion. Heater reception and execution are unobservable.
- `src/transmission_backend.h` provides the injection interface. Keep GPIO, carrier generation, raw sending, and repeat scheduling in the backend layer. Verify the selected Arduino-IRremote API and document shared transmitter state. Keep fake-backend tests independent of hardware.
- `examples/` holds the `BasicControl`, `AllCommands`, `SerialControl`, and `CustomConfiguration` sketches. `tests/` holds desktop GoogleTest coverage. `docs/` holds the API reference, user manual, protocol, hardware, architecture, coding standard, validation, and troubleshooting guides.
- `CMakeLists.txt` builds desktop code and tests. `platformio.ini` configures embedded build targets. Keep `library.properties` and `library.json` consistent. `.github/workflows/` runs formatting, static analysis, desktop tests, and embedded builds.

## Mandatory coding standard

Follow the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html) for library sources, headers, tests, and sketches, except that variables use Hungarian notation.

- Use `PascalCase` for types and functions, `kPascalCase` for constants and enumerators, and `snake_case` for source filenames. Name variables, parameters, and struct fields with a Hungarian type prefix and `PascalCase`, such as `u8FrameCount`. Add `m_` for private class fields, `g_` for mutable globals, and `s_` for local statics. See `docs/CODING_STANDARD.md` for the prefix table. Use lowercase namespaces and `UPPER_SNAKE_CASE` for macros. Include measurement units in names where relevant.
- Use two spaces, no tabs, and an 80-column target. Use Google brace placement, braces for control statements, and namespace-closing comments. Use UTF-8, LF line endings, and a final newline.
- Use self-contained headers with conventional include guards and explicit dependencies. Group includes in this order where applicable: corresponding header, C standard library, C++ standard library, third-party, and project. Separate groups with a blank line. Keep global `using namespace` declarations out of project code.
- Use Doxygen-compatible comments for public interfaces. Document parameters, units, limits, defaults, blocking behavior, and return or error semantics where applicable. Explain non-obvious design constraints in implementation comments.
- Keep embedded code C++11-compatible. Use `.cpp` for Arduino tooling, preserve `setup()` and `loop()` and third-party API names, and document compatibility exceptions in `docs/CODING_STANDARD.md`. Avoid Abseil and desktop-only dependencies in embedded builds.
- Use fixed-width integers and fixed-size waveform buffers. Keep the embedded transmission path free of unnecessary heap allocation, STL containers, recursion, exception or RTTI dependencies, and unsolicited Serial logging. Prefer simple functions and composition.

## Protocol and validation constraints

- Form the 12-bit physical frame as `(0x36 << 6) | command` and emit it MSB first. Command frames are Power `0xD81`, Rotation `0xD82`, TempUp `0xD84`, HeatLevel `0xD88`, Timer `0xD90`, TempDown `0xDA0`, and Animation `0xDBF`.
- Generate exactly 23 alternating durations in microseconds. The first 11 symbols have a mark and space. The final symbol has a mark only. A logical one uses a 1,300 µs mark and a 400 µs space. A logical zero uses a 450 µs mark and a 1,250 µs space.
- Keep trailing silence separate and derive it from the configured period and waveform duration. The nominal start-to-start period is 27,200 µs. Schedule repeats using rollover-safe elapsed time and account for backend overhead. Reject invalid timing, arithmetic overflow, and excessive blocking durations.
- The provisional defaults are 38 kHz and three complete frames per command. The carrier is assumed, and the minimum reliable frame count is unknown. Power, HeatLevel, and Animation have measured waveform evidence. Rotation, TempUp, Timer, and TempDown have reconstructed final-mark timing. Physical playback has been confirmed for all seven commands. See [Validation](docs/VALIDATION.md) for the evidence record.
- Use the physical waveform for transmission. The generic decoder's 10-bit values and UNKNOWN hashes represent different data. Require supporting evidence before changing protocol constants, and update `docs/PROTOCOL.md` and `docs/VALIDATION.md` with that evidence.

## Appliance safety

- Initialization, reset, and example startup must leave the transmitter idle. Each example transmission requires explicit user input. Keep automatic periodic sending out of the library and examples.
- Treat IR commands as one-way button presses. Power, Rotation, and Animation may toggle state. Avoid inferred appliance state and unsupported absolute-state methods such as `SetPower(true)` or `SetTemperature(25)`.
- Test against a heater only under direct supervision and preserve its physical safeguards and thermal protection. Record observed playback results in `docs/VALIDATION.md`. Treat automated tests and compilation as software verification.
- Document that the blocking send API belongs in ordinary application code, outside interrupt handlers and timing-critical real-time tasks. Make no thread-safety guarantees.

## Build, test, and review

Use these commands once the corresponding build files exist. Consult `platformio.ini` for environment names.

```sh
cmake -S . -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
pio run
```

Use a CMake generator that exports a compilation database, such as Ninja, when running `clang-tidy`. Run `clang-tidy -p build` with the paths to the portable `.cpp` files being checked. Run `clang-format --dry-run --Werror` with the paths to the project `.cpp`, `.h`, and `.ino` files. Apply `.clang-format` and `.clang-tidy` to project-owned code and keep third-party and generated files out of analysis. Enable strict warnings on desktop project code and keep GoogleTest outside embedded builds.

Add tests for new behavior. Cover all seven frame values with independent expectations and verify waveform contents, boundaries, configuration rollback, and fake-backend scheduling, including timer rollover and overruns. Keep GoogleTest and embedded dependencies reproducible. Run formatting and applicable tests before completing changes. Attempt representative Uno, ESP32, ESP32-C3, and ESP32-S3 builds for embedded changes and report the actual results and any blockers.

Update the API reference and affected manuals or examples when the public interface changes. Document timing assumptions, configuration bounds, and platform exceptions alongside their implementation. Keep the changelog in Keep a Changelog format.

## Git workflow

Inspect the worktree first and preserve existing user changes. Initialize Git locally if required by the implementation task and use Conventional Commits for logical changes when possible. Use the configured Git identity and report a missing identity if it blocks a commit. Creating or pushing a remote requires explicit authorization. Use MIT as the proposed license subject to owner approval, and use only verified author identities and repository URLs.
