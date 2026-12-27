# Troubleshooting

| Symptom | Checks |
| --- | --- |
| No IR output | Confirm `Begin` succeeded, the sketch receives valid input, and the configured pin matches the driver wiring. Measure the drive GPIO with a scope or logic analyzer. |
| BasicControl shows no startup text | Open Serial Monitor at 115200 baud and enter `h` to show initialization status without sending IR. |
| Entering a key does nothing | Enable **Newline** or **Carriage return** in Serial Monitor and send exactly one key per line. |
| Another ESP32 PWM output changes or stops after a send | On core 2.x, keep other outputs off LEDC channels 0 and 1, or move the carrier as described in [ESP32 PWM channels](ARCHITECTURE.md#esp32-pwm-channels). |
| BasicControl reports `kBackendFailure` on ESP32 | Check that the transmit pin is free and that other code is not using the same PWM resources. If using an earlier build, update the library before retesting repeats with IRremote 4.7.1. |
| BasicControl reports `kTimingOverrun` | A frame or wait took longer than the scheduler allows. A partial transmission may already have gone out. Capture the timings on the bench before sending again. |
| Frame appears electrically but no optical signal | Check LED polarity, MOSFET pinout, LED supply, series resistor, and common ground. Use a demodulating receiver to confirm optical output. |
| Output only works nearby | Align the emitter with the receiver, check for obstructions or strong ambient light, and measure LED current against its component ratings. Verify carrier before changing the driver. |
| Incorrect carrier | Measure the carrier within a mark at the drive GPIO or with a fast optical detector. Compare against the original remote. A demodulating receiver outputs the envelope. |
| Heater ignores the command | Verify the original remote first. Compare all 12 marks, the MSB-first bits, the final mark, and the inter-frame gap with the original remote trace. Confirm model and test conditions. |
| Heater acts multiple times | Send one input at a time and check for repeated serial characters. Compare repetition timing to the original remote and try a lower frame count under supervision. |
| Incorrect frame count | Check `GetFrameCount()`, call overrides, and any `kTimingOverrun`. Count openings of the physical 12-burst frame in the capture. |
| Timing is too short, long, or inconsistent | Restore default settings and compare a raw trace. Check that software interrupts or other tasks leave sufficient execution time and that custom periods have enough overhead margin. |
| Initialization fails | Choose an available output-capable digital pin from the exact board's pinout. Check the selected Arduino core and target board. |
| Compiler cannot find IRremote | Install IRremote 4.4.1 in the IDE or declare `z3t0/IRremote@4.4.1` in PlatformIO. Verify include path capitalization and library folder layout. |
| Duplicate Arduino-IRremote symbols | The backend owns the Arduino-IRremote implementation include. Follow the [multiple-source instructions](ARCHITECTURE.md) for declarations in application code. |
| Different core or dependency will not compile | Retry with the versions pinned in `platformio.ini`, report the board and exact compiler output, and include dependency versions. |

A send failure can occur after some frames were emitted. Observe the heater before trying another command. See [Validation](VALIDATION.md) for bench measurement and supervised playback steps.
