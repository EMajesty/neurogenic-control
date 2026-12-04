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
the on-board divider. Encoder A/B inputs are active-low. `scan` retains the raw
frame and adds decoded P1–P8 push/A/B states.

The TLC diagnostic ceiling is 256/4095 (about 6.25%). It applies to every TLC
command, including values above the ceiling, to keep a single uncalibrated board
at a conservative load. `tlc walk` reports the manifest channel, encoder and
colour while illuminating one output at a time.

```text
profile 1x8 | 2x5 | nav | pads | encoders
scan
stream on | off
monitor on | off
rgb off | red | green | blue
tlc off
tlc channel CHANNEL VALUE
tlc encoder ENCODER RED GREEN BLUE
tlc red | green | blue | walk
adc
pins
```

`monitor on` scans continuously at approximately 2 kHz and reports only changed
encoder inputs; serial summaries remain rate-limited. Use it while turning one
encoder slowly, then use `scan` to capture a complete raw frame. The scan clock
is shared with the TLC: TLC transfers assert BLANK, hold LOAD inactive, shift
all 288 bits, pulse LATCH, and leave SCAN_CLK low before releasing BLANK.

## Encoder push voltage check

The encoder schematic was checked without changing it. Each push input uses a
15 kΩ upper resistor from +5 V and a 10 kΩ lower resistor to GND; the divider
node is labelled `P*_SW_5V` and feeds the corresponding 74HC165 input through
the `P*_SW` net. The nominal unloaded input voltage is therefore:

```text
5 V × 10 kΩ / (15 kΩ + 10 kΩ) = 2.00 V
```

That is below the typical 74HC guaranteed-high threshold of 0.7 × VCC = 2.31 V
at 3.3 V. The owner should measure, with the board powered, at the divider
node (`P*_SW_5V`) and at the matching 74HC165 input pin, both released and
pressed, and record the actual module +5 V and +3.3 V rails. Do not bridge or
rewire the divider during this check; treat a marginal high as a hardware issue
for review.

## Troubleshooting

- Blue or unexpectedly bright output: issue `tlc off`, then use `tlc channel`
  or `tlc encoder` with the reported ceiling; never connect the module to +12 V.
- No TLC response: select `profile encoders`, confirm GP7/8/9 wiring, and run
  `tlc off` followed by `tlc walk`. BLANK should be high while the transfer is
  active; a scope can check 288 SCAN_CLK rising edges and one LATCH pulse.
- No push changes: run `monitor on`, measure the two divider points above, and
  compare raw push bits against the first-Q7-first map. A released push should
  be raw 0 and a pressed push raw 1.
- Wrong A/B direction or missed detents: check the decoded active-low A/B
  states with `scan` while turning slowly, then use `monitor on` for transitions.
- Raw scans change during a TLC test: repeat with `tlc walk` stopped and verify
  that SCAN_CLK returns low and LOAD is high between transactions.
