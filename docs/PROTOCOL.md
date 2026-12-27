# DA2010X infrared protocol

The original project analysis is linked in [the project specification](../initial_prompt.md#4-protocol-specification). The implementation uses the measured and reconstructed physical waveform described there.

## Frame layout

```text
First burst                         Last burst
     1  1  0  1  1  0 | C5 C4 C3 C2 C1 C0
     └── prefix 0x36 ──┘ └─ six command bits ─┘
Most significant bit first
```

The physical frame is `(0x36 << 6) | command`. The six ordinary buttons use one-hot encoding. Animation sets all six command bits. There is no separate header or stop symbol in the reconstructed waveform.

| Command | Command field | Physical frame | On-air bits | Generic decoder |
| --- | --- | --- | --- | --- |
| Power | `0x01` | `0xD81` | `110110000001` | `0x3F2` (derived) |
| Rotation | `0x02` | `0xD82` | `110110000010` | `0x1F2` |
| TempUp | `0x04` | `0xD84` | `110110000100` | `0x2F2` |
| Heat Level | `0x08` | `0xD88` | `110110001000` | `0x372` |
| Timer | `0x10` | `0xD90` | `110110010000` | `0x3B2` |
| TempDown | `0x20` | `0xDA0` | `110110100000` | `0x3D2` |
| Animation | `0x3F` | `0xDBF` | `110110111111` | `0x012` |

The generic decoder displays a separate 10-bit representation. UNKNOWN values are 32-bit hashes used to recognize similar received signals. Transmission always uses the physical column and its 12 burst symbols.

## Modulation and timing

A mark consists of carrier pulses at a nominal 38 kHz. The carrier is assumed from remote-control conventions and remains unmeasured. A space is carrier-off time. The software generates pulse-width symbols with equal default non-final symbol duration.

| Bit | Mark | Space | Non-final total |
| --- | ---: | ---: | ---: |
| 1 | 1300 µs | 400 µs | 1700 µs |
| 0 | 450 µs | 1250 µs | 1700 µs |

```text
1 followed by 0                     Next symbol starts
|<----- 1700 µs ----->|<---- 1700 µs ---->|
| carrier 1300 | 400  |450| silence 1250 |
|██████████████|______|███|______________|···

One default frame (schematic, widths not to scale)
|   first 11 mark/space pairs  | final mark | trailing silence |
|            18700 µs          |  1300 or   | 7200 or 8050 µs  |
|                              |   450 µs   |                  |
^ frame starts                                                ^ next start
|<--------------------------- 27200 µs ----------------------->|
```

The encoder supplies the raw backend with 23 durations. The final entry is a mark. A final one gives a 20,000 µs raw duration and a 7,200 µs nominal gap. A final zero gives 19,150 µs raw and an 8,050 µs nominal gap. The encoder calculates trailing silence from the configured period minus the sum of the raw durations. The scheduler includes time spent inside the backend when waiting for the next start.

Repeated frames carry the same command. Three frames are provisional and the minimum reliable count remains unknown. See [Validation](VALIDATION.md) for per-command evidence, confirmed heater playback, and measurement instructions.
