# Reference candidate mapping (owner approval pending)

This is the human-readable view of
`hardware/reference_mapping.candidate.json`. It is a complete software-test
candidate, **not an approved cable assignment**. The generator resolves every
bit from `hardware/manifest.json`, checks the provisional harness module type,
checks 58 unique baseline inputs, eight unique optional pushes, nine encoder
AB pairs and exactly 58 unique pixels, then emits
`firmware/generated/production_mapping.hpp`.

| Candidate port | Board | Logical range | Pixel range |
|---|---|---|---:|
| MOD1 | buttons-1x8 | Page 1–8, SW1–SW8 | 0–7 |
| MOD2 | buttons-1x8 | Function 1–8, SW1–SW8 | 8–15 |
| MOD3 | buttons-2x5 | Edit mute, solo, arm, track, page, erase, undo, copy, shift, select on SW1–SW10 | 16–25 |
| MOD4 | buttons-2x5 | Transport click, tap, quant, record-mode, fill, repeat, loop, record, stop, play on SW1–SW10 | 26–35 |
| MOD5 | nav | Back=SW2, Up=SW3, Enter=DATA.S1, Left=SW5, Down=SW6, Right=SW7 | 36–41 |
| MOD6 | pads | Pad 1–16 on B1–B16 | 42–57 |
| MOD7–8 | unused | none | none |
| ENC | encoders | P1–P8 rotation/push; DATA rotation | TLC, not SK6812 |

`DATA.S1` is the electrical state shared by navigation SW4 and the DATA shaft
push. It produces exactly one navigation Enter identity. P1–P8 push polarity
remains active-high; ordinary module inputs remain active-low. Encoder TLC
destinations use the nonsequential channel triples in the generated hardware
manifest, never the table above.

The external pad LED order, cable-to-port placement, cable orientation and
every panel label association require powered-off inspection and operator
confirmation. Validate freshness with:

```sh
python3 tools/generate_production_mapping.py --check
```

Do not replace the candidate status or enable commissioned production
illumination until the owner has reviewed a manufactured harness report.
