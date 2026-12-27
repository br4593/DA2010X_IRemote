# Validation

## Evidence and playback

| Command | Waveform evidence | Physical playback |
| --- | --- | --- |
| Power | Measured | Confirmed |
| Rotation | Reconstructed | Confirmed |
| TempUp | Reconstructed | Confirmed |
| HeatLevel | Measured | Confirmed |
| Timer | Reconstructed | Confirmed |
| TempDown | Reconstructed | Confirmed |
| Animation | Measured | Confirmed |

The playback report confirms that a DA2010X heater responded to all seven commands. The transmitter board, carrier setting, frame count, distance, and repeatability are undocumented.

The nominal 38 kHz carrier is assumed. The minimum reliable frame count is unknown. Rotation, TempUp, Timer, and TempDown use reconstructed final-mark timing. Desktop tests verify encoding, configured timing arithmetic, and scheduling against a fake clock. Embedded builds check compilation and linkage.

## Compare the waveform

1. Set up a logic analyzer with a demodulating IR receiver and its recommended supply and decoupling. Use the same receiver, orientation, and sampling settings for both captures. A demodulated active-low output usually reads low during a burst.
2. Capture one button press from the original remote away from the heater. Record the board or instrument, receiver part number, sample rate, distance, press length, and any repeat frames. Measure the carrier with a fast photodiode and oscilloscope if available. A demodulated trace gives only the burst envelope.
3. Run a library sketch and send the same command explicitly. Capture the drive GPIO for electrical timing and the receiver output for optical comparison. Check that GPIO remains idle during startup and reset.
4. Count 12 marks and check the MSB-first prefix and command bits against [Protocol](PROTOCOL.md). Compare the final mark as well as the first 11 mark/space pairs. Record the actual pause from the end of the final mark to the next frame, and measure consecutive first-mark starts against the nominal 27,200 µs period.
5. Repeat across all seven buttons. Receiver distortion and clock resolution can shift measured edges. Record durations and jitter from both traces and retain the traces with the board, firmware, dependency version, and configuration.

## Supervised heater playback

After the bench comparison, use the original remote to confirm the heater responds under the test conditions. Send one library command at a time under direct supervision. Record the configured carrier and frame count, observed action, distance, and whether a single request produces multiple actions. For toggle-like buttons, record the initial observed state and check the state after one transmission. Keep the physical protections in place.

Vary repeat count only after observing baseline behavior. Verify repeatability before documenting a minimum as reliable, and report the test conditions alongside any result. Update the table only when the corresponding command has been tested.
