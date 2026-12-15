# Coding standard

Follow the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html) in library code, tests, and sketches. The project uses C++11 for embedded source, `.cpp` for Arduino tooling, and C-compatible fixed-width headers such as `<stdint.h>` where AVR toolchains need them. Keep Arduino entry points `setup()` and `loop()` and third-party API names. Embedded code should avoid Abseil, exceptions, RTTI dependencies, unnecessary allocation, and STL containers in transmission. Desktop GoogleTest uses the language level required by its pinned release.

## Names and layout

| Element | Style |
| --- | --- |
| Classes, structs, enums, functions, methods | `PascalCase` |
| Named constants and enum values | `kPascalCase` |
| Variables, parameters, struct fields, C++ file names | `snake_case` |
| Class data members | `snake_case_` |
| Namespaces | Lowercase |
| Macros and header guards | `UPPER_SNAKE_CASE` |

Use two-space indentation, an 80-column target, Google brace placement, and braces for control statements. Place pointer and reference symbols with the type. Prefer names that spell out units, such as `frame_period_us`. Add closing namespace comments. Use UTF-8, LF line endings, and a final newline.

Headers are self-contained with conventional include guards. Separate the corresponding header, C headers, C++ headers, third-party headers, and project headers into groups as applicable. Use explicit includes and keep global `using namespace` out of headers.

Document public APIs with Doxygen-compatible comments that describe the caller contract, including units, outcomes, and blocking behavior. Explain intent in comments when it adds information beyond the code. Keep state and validation in the owning layer. Prefer scoped enums, fixed-size values, const correctness, and narrow public interfaces.

## Tools

Run formatting from the repository root. The CI workflow uses Clang tooling version 18.

```sh
git ls-files -z -- '*.h' '*.hpp' '*.cpp' '*.ino' | xargs -0 clang-format --dry-run --Werror
```

Replace `--dry-run --Werror` with `-i` to apply formatting. For portable static analysis, configure CMake with a compilation database generator such as Ninja.

```sh
cmake -S . -B build-lint -G Ninja -DBUILD_TESTING=OFF -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
clang-tidy -p build-lint src/da2010x_protocol.cpp src/daewoo_da2010x.cpp src/transmission_backend.cpp
```

The clang-tidy configuration covers portable sources and their owned headers. Desktop CMake treats project warnings as errors. Arduino third-party sources keep their toolchain warning settings.

## Review checklist

- Run formatting, portable static analysis, desktop tests, and applicable embedded builds.
- Check that protocol changes have trace evidence and independent expected values in tests.
- Review repeat scheduling, arithmetic bounds, rollover, and partial-send errors.
- Confirm sketches require explicit input and initialization leaves IR idle.
- Update the API reference, manual, and validation notes when their contracts change.
