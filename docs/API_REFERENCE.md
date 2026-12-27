# API reference

Include `<daewoo_da2010x.h>` for the controller, or `<da2010x_protocol.h>` for standalone protocol functions. The interfaces are in namespace `da2010x`. All durations are in microseconds unless stated otherwise.

## Controller

| Signature | Behavior and return value |
| --- | --- |
| `DaewooDA2010X()` | Arduino-only constructor. Uses the shared Arduino-IRremote backend and default configuration. Leaves the controller uninitialized. |
| `explicit DaewooDA2010X(TransmissionBackend& backend)` | Supplies a backend on any platform. The backend must outlive the controller. Applies the same defaults and leaves the controller uninitialized. |
| `bool Begin(uint8_t tx_pin)` | Configures an available, output-capable Arduino pin and leaves it idle. Returns true on success. On observable failure it sets `kBackendFailure` and leaves this controller uninitialized, including after failed reinitialization. |
| `bool Send(Command command)` | Sends the indicated button with the configured repeat count. Uses the same preconditions and errors as the overload. |
| `bool Send(Command command, uint8_t frame_count)` | Sends 1–8 complete frames for this call. The first argument must be a supported button and `Begin` must have succeeded. Returns true if the local transmission and schedule completed. On failure see `GetLastError()`. |
| `bool Power()` | Calls `Send(Command::kPower)`. |
| `bool Rotation()` | Calls `Send(Command::kRotation)`. |
| `bool TempUp()` | Calls `Send(Command::kTempUp)`. |
| `bool TempDown()` | Calls `Send(Command::kTempDown)`. |
| `bool HeatLevel()` | Calls `Send(Command::kHeatLevel)`. |
| `bool Timer()` | Calls `Send(Command::kTimer)`. |
| `bool Animation()` | Calls `Send(Command::kAnimation)`. |
| `bool SetFrameCount(uint8_t frame_count)` | Accepts 1–8 total frames. Default 3. Returns false with `kInvalidFrameCount` on rejection. |
| `uint8_t GetFrameCount() const` | Returns the current default number of frames. |
| `bool SetCarrierFrequency(uint8_t carrier_khz)` | Accepts 30–60 kHz inclusive. Default 38 kHz, assumed. Returns false with `kInvalidConfiguration` on rejection. |
| `uint8_t GetCarrierFrequency() const` | Returns the configured carrier in kHz. |
| `bool SetConfiguration(const ProtocolConfig& config)` | Applies a complete valid configuration. Returns false with `kInvalidFrameCount` for an invalid count, or `kInvalidConfiguration` for invalid carrier or timing. |
| `ProtocolConfig GetConfiguration() const` | Returns a copy of the current settings. |
| `bool IsInitialized() const` | Returns true after a successful `Begin`, until a subsequent `Begin` fails. |
| `Error GetLastError() const` | Returns the most recent mutating operation's status. Successful operations set `kNone`. Getters leave the status intact. |

The controller is noncopyable. Configuration can be set before or after `Begin`. Setters leave prior settings intact when they reject an update. Initialization, configuration and getters perform no frame transmission.

Send methods and button helpers block for approximately `frame_count * frame_period_us`, including the final silence. Defaults give 81.6 ms for three frames, and the maximum configured duration is 400 ms before jitter and setup overhead. Keep calls out of interrupt handlers and timing-critical tasks. Use the backend from one execution context at a time. A failure during sending can follow partial or complete on-air frames. Heater reception is unknown.

```cpp
if (heater.Begin(4)) {
  heater.SetFrameCount(2);
  heater.SetCarrierFrequency(38);
  if (explicit_button_press) {
    const bool sent = heater.Send(da2010x::Command::kHeatLevel, 1);
    const da2010x::Error status = heater.GetLastError();
    // Report sent and status to the user.
  }
}
```

Here `heater` is a controller and `explicit_button_press` comes from user input. See [User manual](USER_MANUAL.md) for a complete sketch.

### Error

| Value | Meaning |
| --- | --- |
| `kNone` | Initial status or successful operation. |
| `kNotInitialized` | `Send` requires a successful `Begin`. |
| `kInvalidCommand` | The field is outside the seven defined commands. |
| `kInvalidFrameCount` | Frame count is outside 1–8. |
| `kInvalidConfiguration` | Carrier or waveform timing violates configured limits. |
| `kBackendFailure` | Backend reported an observable local failure. The Arduino backend checks GPIO capability and ESP32 LEDC configuration. Arduino ESP32 core 3.x also reports whether the PWM pin was released. |
| `kTimingOverrun` | A frame call exceeded its period, or a repeat was due to start more than 100 µs late. Later repeats are skipped. Lateness after the final frame period is accepted. |

Send checks initialization, command, and frame count in that order before generating a waveform.

## Protocol types and functions

`Command : uint8_t` holds six-bit button fields. Values are `kPower = 0x01`, `kRotation = 0x02`, `kTempUp = 0x04`, `kHeatLevel = 0x08`, `kTimer = 0x10`, `kTempDown = 0x20`, and `kAnimation = 0x3F`.

### Constants

| Symbol | Value | Meaning |
| --- | --- | --- |
| `kPrefix` | `0x36` | Fixed six-bit prefix. |
| `kFrameBits` | 12 | Physical frame width. |
| `kCommandBits` | 6 | Command field width. |
| `kCarrierKhz` | 38 | Nominal carrier in kHz. |
| `kDefaultFrameCount` | 3 | Total frames per press by default. |
| `kLongMarkUs` / `kShortMarkUs` | 1300 / 450 | Default one and zero marks. |
| `kShortSpaceUs` / `kLongSpaceUs` | 400 / 1250 | Default one and zero spaces. |
| `kFramePeriodUs` | 27200 | Default frame start-to-start period. |
| `kRawTimingCount` | 23 | Eleven mark/space pairs and one final mark. |
| `kMinCarrierKhz` / `kMaxCarrierKhz` | 30 / 60 | Inclusive carrier limits in kHz. |
| `kMaxFrameCount` | 8 | Inclusive upper limit for complete frames. |
| `kMinTimingUs` / `kMaxTimingUs` | 100 / 4000 | Inclusive limits for each mark or space. |
| `kMaxFramePeriodUs` | 50000 | Inclusive upper limit for the frame period. |
| `kMinTrailingSilenceUs` | 1000 | Inclusive lower limit for silence after the longest command. |

### ProtocolConfig

| Field | Default | Valid range |
| --- | --- | --- |
| `uint8_t carrier_khz` | 38 kHz | 30–60 kHz |
| `uint8_t frame_count` | 3 | 1–8 total frames |
| `uint16_t long_mark_us` | 1300 | 100–4000 and greater than `short_mark_us` |
| `uint16_t short_mark_us` | 450 | 100–4000 and less than `long_mark_us` |
| `uint16_t short_space_us` | 400 | 100–4000 and less than `long_space_us` |
| `uint16_t long_space_us` | 1250 | 100–4000 and greater than `short_space_us` |
| `uint32_t frame_period_us` | 27200 | At most 50000 and at least 1000 longer than every supported waveform with these timings |

These limits bound software blocking and arithmetic. They allow experimental settings and convey no compatibility guarantee. The 1000 µs minimum silence is a provisional allowance for backend overhead and has not been measured on hardware. A period near the limit can still return `kTimingOverrun`.

### Waveform

A default-constructed `Waveform` has zero-filled `uint16_t timings_us[kRawTimingCount]`, zero `uint32_t duration_us`, and zero `uint32_t trailing_silence_us`. After successful generation, timings alternate starting and ending with a mark. The sum of the timings is `duration_us`. The remaining configured period is `trailing_silence_us`.

| Signature | Behavior and return value |
| --- | --- |
| `bool IsValidCommand(Command command)` | Returns true for the seven documented fields. |
| `uint16_t Encode(Command command)` | Returns the 12-bit physical frame or zero for an unsupported field. |
| `bool IsValidFrameCount(uint8_t frame_count)` | Returns true for 1–8 frames inclusive. |
| `bool IsValidConfiguration(const ProtocolConfig& config)` | Returns true when carrier, frame count, symbol durations, and period satisfy the stated limits for every command. |
| `bool GenerateWaveform(Command command, const ProtocolConfig& config, Waveform& waveform)` | Generates one waveform when the command and full configuration are valid. Returns true on success. Returns false and leaves `waveform` intact on failure. |

These functions perform no hardware I/O and require no initialization. Example with a default configuration.

```cpp
da2010x::Waveform waveform;
const bool generated = da2010x::GenerateWaveform(
    da2010x::Command::kPower, da2010x::ProtocolConfig{}, waveform);
```

## Backend extension interface

`TransmissionBackend` is a non-owning interface with a protected destructor. Implementations can be placed on the stack or have static storage. Include `<transmission_backend.h>` to implement one. The [desktop fake](../tests/fake_transmission_backend.h) is a usage example.

| Signature | Contract |
| --- | --- |
| `virtual bool Initialize(uint8_t tx_pin)` | Configure an output and leave it idle. Return true on successful configuration and false on observable failure. |
| `TransmissionResult SendFrames(uint8_t tx_pin, const Waveform& waveform, uint8_t carrier_khz, uint8_t frame_count)` | Requires a successfully initialized pin, a generated waveform, carrier in kHz within range, and a count of 1–8. Blocks through the last frame period and returns the scheduler result. |
| `virtual uint32_t GetTimeUs()` (protected) | Return the free-running time in microseconds modulo 2³². |
| `virtual void WaitUntil(uint32_t start_us, uint32_t duration_us)` (protected) | Wait until unsigned elapsed time from `start_us` reaches `duration_us`. The clock must continue to advance across sends and waits. |
| `virtual bool SendFrame(uint8_t tx_pin, const Waveform& waveform, uint8_t carrier_khz)` (protected) | Send just the raw timings synchronously using an initialized pin. Return false only on an observable local failure. |
| `TransmissionBackend& GetIrremoteBackend()` | Arduino-only accessor in `<irremote_backend.h>`. Returns the process-wide Arduino-IRremote backend used by the default controller constructor. |

`TransmissionResult` has three values. `kCompleted` means all frame periods completed. `kBackendFailure` means the backend explicitly reported a send failure. `kTimingOverrun` means raw transmission exceeded the current period or a wait before a repeat finished more than `TransmissionBackend::kMaxWaitLatenessUs` (100 µs) late.
