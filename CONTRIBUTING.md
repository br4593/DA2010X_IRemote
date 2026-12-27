# Contributing

Read [AGENTS.md](AGENTS.md), the [coding standard](docs/CODING_STANDARD.md), and the [protocol description](docs/PROTOCOL.md) before making changes. Preserve the distinction between decoder values, physical frames, and observed playback. Include captures and measurement conditions with any protocol or validation changes.

## Local checks

```sh
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
pio run
```

Desktop tests fetch a SHA-256-pinned GoogleTest 1.15.2 archive on first configure. For an offline build, supply the unpacked, verified source directory through `-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=/path/to/googletest-1.15.2`. To build only the portable libraries, configure with `-DBUILD_TESTING=OFF`.

PlatformIO builds BasicControl by default. Set `PLATFORMIO_BUILD_FLAGS` to one of the following flags for an alternative sketch, then run `pio run` or select a board with `-e`. Each flag selects one sketch.

| Sketch | Flag |
| --- | --- |
| AllCommands | `-D DA2010X_EXAMPLE_ALL_COMMANDS` |
| SerialControl | `-D DA2010X_EXAMPLE_SERIAL_CONTROL` |
| CustomConfiguration | `-D DA2010X_EXAMPLE_CUSTOM_CONFIGURATION` |

For example, in a POSIX shell run `PLATFORMIO_BUILD_FLAGS="-D DA2010X_EXAMPLE_SERIAL_CONTROL" pio run -e uno`. In PowerShell set `$env:PLATFORMIO_BUILD_FLAGS = '-D DA2010X_EXAMPLE_SERIAL_CONTROL'` before invoking PlatformIO. Unset it to return to BasicControl.

For bench tests on an ESP32 Dev Module, `pio run -e esp32-all-commands -t upload` uploads AllCommands and `pio run -e esp32 -t upload` uploads BasicControl. Aim the emitter away from the heater, then run `pio device monitor` and press Enter after each key.

Follow the documented formatting and static analysis commands. Add tests for new behavior, update affected documentation, and use Conventional Commits when practical. Report actual compile and hardware validation outcomes separately.
