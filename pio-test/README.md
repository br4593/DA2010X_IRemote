# ESP32 WROOM bench test

Open this folder as a PlatformIO project. Both environments build the parent library for the ESP32 Dev Module profile. Connect the transmitter control input to GPIO4 and aim the emitter away from the heater during bench tests.

## All commands

Run these commands from this folder.

```sh
pio run -e all-commands
pio run -e all-commands -t upload
pio device monitor -e all-commands
```

The monitor runs at 115200 baud. Enter one key at a time to send a command. The sketch prints `Command sent.` when local transmission completes.

| Key | Command |
| --- | --- |
| `p` | Power |
| `r` | Rotation |
| `u` | Temperature Up |
| `d` | Temperature Down |
| `s` | Sun |
| `t` | Timer |
| `a` | Animation |

## Basic control

The default `esp32dev` environment runs BasicControl.

```sh
pio run
pio run -t upload
pio device monitor
```

At 115200 baud, enter `h` to check initialization or `p` to send Power. The sketch reports local transmission or a specific error.
