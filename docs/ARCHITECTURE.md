# Architecture

```mermaid
flowchart LR
    App[Arduino sketch] --> Api[DaewooDA2010X]
    Api --> Protocol[Portable protocol encoder]
    Api --> Backend[TransmissionBackend scheduler]
    Backend --> IRremote[Arduino-IRremote backend]
    Backend --> Fake[Desktop fake backend]
    IRremote --> GPIO[GPIO and carrier output]
```

The protocol module owns command values, waveform generation, and configuration validation. It expresses a physical frame as a fixed buffer of 23 durations and two 32-bit durations for the raw total and trailing silence. A CMake target builds the protocol without a controller or a hardware dependency.

The public controller owns its configuration and stores a reference to the backend. Configuration changes are validated in full before committing. `Begin` initializes the selected output only, and `Send` builds one waveform and reuses it for every frame in that button press. Errors distinguish rejected input, observable backend failure, and schedule overruns.

```mermaid
sequenceDiagram
    participant Sketch
    participant Controller
    participant Protocol
    participant Scheduler
    participant IRremote
    Sketch->>Controller: Send(eCommand, u8FrameCount)
    Controller->>Protocol: GenerateWaveform(eCommand, stConfig)
    Protocol-->>Controller: Raw timings and trailing silence
    Controller->>Scheduler: SendFrames(u8TxPin, stWaveform, u8CarrierKhz, u8FrameCount)
    loop Every requested frame
        Scheduler->>IRremote: SendFrame(u8TxPin, stWaveform, u8CarrierKhz)
        IRremote-->>Scheduler: Local call completes
        Scheduler->>Scheduler: Wait for frame deadline using elapsed time
    end
    Scheduler-->>Controller: TransmissionResult
    Controller-->>Sketch: Success flag and stored Error
```

The scheduler measures around raw calls and waits out the remainder of each period, including the final period. Unsigned elapsed-time subtraction tolerates the microsecond clock wrapping. Each repeat uses the observed start reference so a late start does not compress the next period. A raw call that exceeds the configured period or a wait more than 100 µs late halts later repeats. Lateness after the final period is accepted because the command is already complete. GPIO latency, interrupts, and the carrier backend add real edge jitter.

The Arduino backend compiles the Arduino-IRremote implementation in one translation unit and uses its global `IrSender`. On AVR, it passes raw timings to `sendRaw`. On ESP32, it configures LEDC for each frame, calls IRremote's mark and space methods, and releases LEDC after the final mark. This keeps the pin attachment consistent across repeats even with IRremote versions that cache their own carrier setup. Instances share the transmitter and PWM resources, so serialize calls across instances. Adding a separate implementation include of `IRremote.hpp` to the same sketch can cause duplicate definitions. The [Arduino-IRremote multiple-source instructions](https://github.com/Arduino-IRremote/Arduino-IRremote/tree/v4.4.1#using-the-new-hpp-files) explain declaration-only inclusion. This library exposes no receive interface.

### ESP32 PWM channels

On Arduino ESP32 core 2.x, including the version pinned in `platformio.ini`, every send reconfigures LEDC channel 0 and its timer, and leaves the channel at zero duty. Channel 1 uses the same timer. Keep other PWM outputs off channels 0 and 1, since a send disturbs them without reporting an error.

To move the carrier, define `SEND_LEDC_CHANNEL` for the whole build, for example `build_flags = -D SEND_LEDC_CHANNEL=6` in PlatformIO. That example reserves channels 6 and 7 instead, because core 2.x pairs each even channel with the next odd one. A `#define` in the sketch has no effect because the library is compiled separately. On core 3.x, the core assigns the channel by pin and `SEND_LEDC_CHANNEL` is unused.

The desktop fake records pins, frame contents, carrier, and start times. It advances a controllable clock and injects delays and local failures. Tests exercise the same scheduler and controller used on Arduino. ESP32 backend tests simulate LEDC and IRremote's cached carrier behavior. Bench validation is required for ESP32 timer behavior, AVR software PWM timing, and heater response.

## Roadmap

Future work includes a native ESP32 RMT backend, an IR receiver/decoder, non-blocking transmission and a queue, FreeRTOS integration, ESPHome and Home Assistant integrations, MQTT, and support for additional models after protocol verification.
