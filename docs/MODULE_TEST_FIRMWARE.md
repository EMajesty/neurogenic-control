# Pico module-test firmware

`firmware/module_test` is separate RP2040 firmware for testing one module at a
time without the brain PCB. It covers `buttons-1x8`, `buttons-2x5`, `nav`,
`pads`, and `encoders`; the brain module is excluded.

## Pico test-header wiring

| Module header signal | Pin | Pico GPIO | Pico physical pin | Direction |
| --- | ---: | ---: | ---: | --- |
| GND | 1 | GND | 38 (or 33) | power |
| +3.3V logic | 2 | 3V3(OUT) | 36 | power |
| SCAN_CLK | 3 | GP2 | 4 | output |
| SCAN_LOAD | 4 | GP3 | 5 | output |
| BUTTON_DATA | 5 | GP4 | 6 | input |
| RGB_DIN | 6 | GP5 | 7 | output |
| OPTIONAL_ANALOG_OR_NC | 7 | GP26/ADC0 | 31 | input |
| RGB_DOUT | 8 | leave unconnected | — | not tested |
| GND | 9 | GND | 38 (or 33) | power |
| +5V illumination | 10 | VBUS | 40 | power, warning below |

For the encoder board use its connector definition from the manifest: pin 5 is
`BUTTON_DATA`, pin 6 is GP7 (`TLC_DATA`), pin 7 is GP8 (`TLC_LATCH`), and pin 8
is GP9 (`TLC_BLANK`). Pins 1, 2, 3, 4, 9, and 10 retain the table above. GP2
is shared as the TLC clock.

Only Pico-to-module RGB input is tested. Leave RGB_DOUT disconnected. The
Pico's VBUS is 5 V only while USB is connected. Start with `rgb off` and
`tlc off`, use a current-limited USB supply, and do not connect +12 V anywhere.
Disconnect power before changing Dupont wiring. The low-brightness RGB/TLC
commands are intended for one board, not a full panel load.

## Build and use

```sh
nix develop
cmake -S firmware/module_test -B build/module-test -G Ninja -DPICO_BOARD=pico
cmake --build build/module-test
```

Flash `build/module-test/neurogenic_module_test.uf2` while holding BOOTSEL.
Open the USB serial device at any baud rate. Select a profile and use `scan` or
`stream on`; the raw value is in first-Q7-first order from `hardware/manifest.json`.
Ordinary buttons are active-low, while encoder push inputs are active-high after
the on-board divider. Exercise every switch, pad, encoder A/B pair, and nav data
encoder. `rgb red|green|blue` tests addressable LEDs; `tlc test` tests one
low-current encoder-driver channel.

```text
profile 1x8 | 2x5 | nav | pads | encoders
scan
stream on | off
rgb off | red | green | blue
tlc off | test
adc
pins
```
