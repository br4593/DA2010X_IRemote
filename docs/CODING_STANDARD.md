# Coding standard

Follow the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html) in library code, tests, and sketches, except that variables use the Hungarian notation described below. The project uses C++11 for embedded source, `.cpp` for Arduino tooling, and C-compatible fixed-width headers such as `<stdint.h>` where AVR toolchains need them. Keep Arduino entry points `setup()` and `loop()` and third-party API names. Embedded code should avoid Abseil, exceptions, RTTI dependencies, unnecessary allocation, and STL containers in transmission. Desktop GoogleTest uses the language level required by its pinned release.

## Names and layout

| Element | Style |
| --- | --- |
| Classes, structs, enums, functions, methods | `PascalCase` |
| Named constants and enum values | `kPascalCase` |
| Variables, parameters, struct fields | Type prefix and `PascalCase`, such as `u8FrameCount` |
| Private class data members | `m_` and the prefixed name, such as `m_stConfig` |
| Mutable namespace-scope variables | `g_` and the prefixed name, such as `g_objHeater` |
| Function-local static variables | `s_` and the prefixed name, such as `s_cKey` |
| C++ file names | `snake_case` |
| Namespaces | Lowercase |
| Macros and header guards | `UPPER_SNAKE_CASE` |

### Hungarian type prefixes

| Prefix | Type |
| --- | --- |
| `b` | `bool` |
| `c` | `char` |
| `u8`, `u16`, `u32` | `uint8_t`, `uint16_t`, `uint32_t` |
| `u` | `unsigned int` |
| `e` | Enumeration |
| `st` | Struct that holds plain data |
| `obj` | Class instance or test fake |
| `a` | Array, followed by the element prefix, such as `au16TimingsUs` |
| `p` | Pointer, followed by the target prefix, such as `pu16TimingsUs` |
| `pfn` | Function pointer |
| `sz` | Null-terminated C string |
| `str` | `std::string` in desktop tests |
| `vec` | `std::vector` in desktop tests |

A reference takes the prefix of the type it refers to. Named constants and enum values keep `k` without a type prefix. Types, functions, and third-party names take no prefix. Change the prefix whenever a variable's type changes.

Use two-space indentation, an 80-column target, Google brace placement, and braces for control statements. Place pointer and reference symbols with the type. Prefer names that spell out units, such as `u32FramePeriodUs`. Add closing namespace comments. Use UTF-8, LF line endings, and a final newline.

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

The clang-tidy configuration covers portable sources and their owned headers, and checks the scope and type prefixes of their variables. Check names in sketches, tests, and the Arduino backend during review. Desktop CMake treats project warnings as errors. Arduino third-party sources keep their toolchain warning settings.

## Review checklist

- Run formatting, portable static analysis, desktop tests, and applicable embedded builds.
- Check that protocol changes have trace evidence and independent expected values in tests.
- Review repeat scheduling, arithmetic bounds, rollover, and partial-send errors.
- Confirm sketches require explicit input and initialization leaves IR idle.
- Update the API reference, manual, and validation notes when their contracts change.
