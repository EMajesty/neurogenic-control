# HW-006C validation

HW-006C consumes the normative NEUROGENIC contract at
`c163f6ea27a3bfbc6a15e19645a20305749f8688`; the controller baseline is
`cc0cbc42a7b775a9de6964e2545192876437483b`. The vendored header SHA-256 is
`63ac9ede59c0f8b49f9b5d3aa3595c6396237d07a99a576dc15b6d3ad042c3e1`.
Normative baseline and 1.4 fixture hashes are respectively
`e592f11b34ecbc8d3b21b09d7f91064eadd90a79bab80e5478e3782c1b9c804d`
and `f09a7737282db177debec1a9175cb00f289d8f3ed88fa358f6819289ef76ea8b`.

## Implementation

`ProductionSession` is a fixed-capacity controller-side state machine. It
selects minor 1.3 or 1.4, advertises only configured known capabilities,
publishes canonical inventories and authoritative snapshots, attaches the
host-owned generation to input, suppresses unnegotiated pushes, validates
encoder LED destinations, and clears session/renderer state on replacement.
The frame decoder has a 536-byte fixed buffer, the payload/frame bounds remain
256/268 bytes, and the transmit queue holds 32 complete frames. Overflow is
counted; input overflow queues an authoritative snapshot. Session work does not
allocate dynamically.

The production RP2040 profile runs the actual scanner, debounce, quadrature,
shared-clock and renderer/driver paths. Generated manifest connectivity maps
P1-P8 pushes and rotations; DATA shaft push maps once to navigation Enter.
Ordinary module semantic placement still depends on the explicitly unapproved
harness configuration and is not invented here. HW-007 must bind an
owner-approved harness mapping before end-to-end musical acceptance.

`RendererFeedback` passes final host perceptual RGB/brightness/mode to the
existing renderer in constant-magnitude mode. It performs no parameter
normalization or operational recoloring. Existing calibration, interpolation,
gamma, global ceiling, combined 900 mA modeled limiter and nonsequential
manifest TLC mapping remain authoritative. Session replacement requests
all-off; an active hardware transaction finishes through existing ownership.
Illumination remains disabled at boot.

The diagnostic target remains text CDC. The production target contains no
stdio USB or unsolicited text and currently has no binary USB endpoint; the
transport boundary is deliberately HW-007 scope.

## Validation results

The following passed on 2026-11-29:

- pinned upstream header, both fixture hashes and MIT license verification;
- generated manifest, harness, calibration and combined 16-vector fixture
  header freshness;
- native build and 6/6 CTest targets;
- ASan/UBSan build and 6/6 CTest targets;
- 20 Python cases across diagnostic utility (1), workflow (10), and protocol
  fixture/schema validation (9);
- all ten exact 1.3 and six exact normative 1.4 frames through the production
  encoder and fixed decoder;
- approved upstream clean-archive `controller_v2_protocol_tests` and
  `controller_v2_protocol_14_tests` both passed against the host production
  codec/session;
- 1.3 fallback, 1.4 no-options, push-only, RGB-only and both-options sessions;
- push suppression/publication, extended snapshot ordering, DATA/push/encoder
  physical mapping, LED destination validation, explicit off, duplicate/gap,
  heartbeat timeout, queue pressure, partial input, CRC rejection and maximum
  frame bounds;
- RP2040 Release cross-build of both profiles with Pico SDK 2.1.1.

Final post-commit hashes are reported in the completion report because source
identity changes at commit. The pre-commit resource results were:

| Profile | text | data | BSS | UF2 bytes |
|---|---:|---:|---:|---:|
| diagnostic | 124,284 | 0 | 5,304 | 248,832 |
| production transport stub | 146,236 | 0 | 1,628 | 292,864 |

Physical execution, USB host interoperability, electrical behavior, scan
timing, optical output and approved full-harness mapping are **NOT RUN**.

## HW-007 requirements

Add the production TinyUSB binary CDC endpoint, feed bytes through the fixed
decoder, drain encoded frames nonblocking, connect/disconnect on real USB
lifecycle, expose queue counters, bind the approved baseline harness mapping,
and run the upstream host against hardware and simulated disconnect/pressure
conditions. Keep the text diagnostic target separate and retain safe
illumination enablement and physical acceptance gates.

## HW-007 correction record

HW-007 corrected four production limitations in the original implementation:
baseline LED_RENDER was not accepted; established STATE_SYNC recovery was
rejected; the snapshot bitmap depended on delivered events; and TX admission
consumed sequences/lost recovery under pressure. It also replaced production
hardcoded bit tables with a generated complete candidate mapping and supplied
the TinyUSB endpoint. See `HW_007_VALIDATION.md`; the historical results above
remain for provenance.
