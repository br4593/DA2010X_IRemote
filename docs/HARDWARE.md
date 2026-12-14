# Hardware setup

## Parts and pins

Use a current-limited IR LED, preferably a 940 nm emitter such as the [Vishay TSAL6200](https://www.vishay.com/docs/81010/tsal6200.pdf), a low-side logic-level MOSFET, a series resistor for the LED, and a common ground. Keep this circuit on the low-voltage side of the setup and aim it at the heater's existing IR receiver.

| Example board | Logic | Example transmit pin |
| --- | --- | --- |
| Arduino Uno R3 or classic Nano | 5 V | D4 |
| ESP32 Dev Module | 3.3 V | GPIO4 |
| ESP32-C3-DevKitM-1 | 3.3 V | GPIO4 |
| ESP32-S3-DevKitC-1 | 3.3 V | GPIO4 |

Check the exact board pinout and use an available output-capable pin. Avoid flash/PSRAM, boot-strapping, USB, or other pins required by your board. ESP32 GPIO signals must stay within their rated voltage. The selected pin in these sketches carries the MOSFET gate signal only. See the [Uno pinout](https://docs.arduino.cc/hardware/uno-rev3/), [Nano pinout](https://docs.arduino.cc/hardware/nano/), [ESP32-DevKitC guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/hw-reference/esp32/get-started-devkitc.html), [C3 guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32c3/esp32-c3-devkitm-1/user_guide.html), and [S3 pinout](https://documentation.espressif.com/projects/arduino-esp32/en/latest/boards/ESP32-S3-DevKitC-1.html).

## Low-side driver example

```text
LED supply ── R_LED ── IR LED anode → cathode ── drain
                                               N-MOSFET
D4 / GPIO4 ── 330 Ω ──┬─────────────────────── gate
                      └── 100 kΩ ── GND        source ── GND

Board GND ────────────────────────────────────────────── GND
LED supply GND ────────────────────────────────────────── GND
```

The gate resistor limits charging current and the pull-down keeps the transistor off while the GPIO is high impedance. Choose a logic-level part with on-resistance specified at the available gate voltage, such as at 2.5 V for a 3.3 V output. Check the MOSFET pinout and rated gate voltage. Confirm the LED polarity from its datasheet and check resistor power, LED current, supply tolerance, and component ratings for the actual circuit.

With an assumed LED forward voltage of 1.3 V, an assumed driver drop of 0.1 V, and a 20 mA target current during a carrier pulse, use `R = (V_supply - V_LED - V_driver) / I`.

| LED supply | Calculated resistance | Example standard value | Estimated current |
| --- | ---: | ---: | ---: |
| 5.0 V | 180 Ω | 180 Ω | 20 mA |
| 3.3 V | 95 Ω | 100 Ω | 19 mA |

At nominal conditions, `I²R` is about 72 mW for the 180 Ω resistor and 36 mW for the 100 Ω resistor while on. A ¼ W resistor exceeds these illustrative steady-on estimates. Recalculate current at maximum supply voltage and minimum diode drop and verify the actual current before operating. A 5 V LED supply with a 3.3 V gate driver is possible in this low-side circuit with common ground and a suitable MOSFET.

## Receiver for validation

Use a separate demodulating receiver such as the [Vishay TSOP38238](https://www.vishay.com/docs/82491/tsop382.pdf) to observe the envelope. Connect its supply, ground, and output according to the exact datasheet and decouple its supply. Connect output to a logic analyzer or input pin rated for that output voltage. Power the receiver at a supported 3.3 V for a 3.3 V input or use appropriate level shifting. Aim the transmitter and original remote at the same receiver for comparison. Use an oscilloscope on the low-voltage drive signal or a fast optical detector to measure the carrier itself, since a demodulating receiver removes it.
