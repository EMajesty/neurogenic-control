# HW-007A embedded resource and recovery validation

HW-007A starts at `e70ab4835463b2503fffb42004e3d0485c48d07f` and retains
the pinned host contract `c163f6ea27a3bfbc6a15e19645a20305749f8688`.
Physical execution and stack high-water measurement are **NOT RUN**.

## Corrections

- `discard_pending_input()` no longer creates a 32-frame (~8.5 KiB) automatic
  array. A single stable pass compacts the circular queue in place, retains
  control-plane order across wrap, and leaves sequence numbers unchanged.
- Protocol and decoder work frames are object-owned bounded storage. This makes
  their BSS cost explicit and removes nested full-frame automatic objects.
- `InputPublisher`, used by `production_main.cpp` and its native tests, clears
  scanner events when the session input boundary changes. Session replacement,
  recovery, TX overflow and every STATE_SYNC establish a boundary. Events from
  before an authoritative snapshot therefore cannot follow it; later physical
  transitions remain publishable.
- Transport epoch handling now always invalidates staged TX. RESET, HELLO and
  STATE_SYNC preserve following RX bytes because they may be valid new-session
  frames in the same USB transfer. Asynchronous replacement, timeout, sequence
  failure and disconnect reset the decoder and flush staged RX, preventing a
  partial old frame from crossing the boundary.
- The host contract says LED_RENDER brightness is final perceptual brightness.
  `NG_LED_DIM` no longer halves that value a second time. Tests pass the frame
  through `RendererFeedback`, calibration, gamma conversion and electrical
  preparation; explicit off remains exactly zero and current limiting remains
  last.
- The diagnostic main loop's large state objects are now static. This was found
  by the same audit even though the reported critical defect was in production.

## Embedded stack evidence

Configure with `-DNEUROGENIC_STACK_USAGE=ON`, then run:

```sh
python tools/report_stack_usage.py build/hw007a-pico --limit 40
```

The RP2040 Release compiler reports these production frames: main 264 bytes,
BinaryTransport service 120, session receive 104, scanner scan 32, button
update 112, renderer 88, current preparation 104 and TLC transfer 40. In-place
queue compaction is 40 bytes. A conservative ordinary main → transport →
session chain is about 488 bytes before compiler-unreported assembly and
interrupt nesting. TinyUSB task's largest reported C frame is 104 bytes.

The linker map reserves 2,048 bytes for core 0 (`0x20041800..0x20042000`). Core
1 is not started and this image has no nonzero `.stack1_dummy` reservation.
The evidence therefore leaves over 1.5 KiB relative to the largest identified
ordinary production chain, but this is an estimate, not a measured bound.
HW-008 must instrument the target stack high-water mark while USB, scanning and
illumination are stressed, including interrupt nesting.

The diagnostic entry frame fell from 9,424 bytes before static placement to
1,376 bytes. Static placement increases BSS but avoids relying on the 2 KiB
stack for persistent diagnostic state; its smaller remaining margin also needs
the HW-008 high-water measurement.

## Validation

Pre-commit results:

- Native CTest with actual pinned-host interoperability: 10/10 passed; all five
  negotiated personalities passed.
- ASan/UBSan CTest: 10/10 passed.
- `resource_safety_tests`: 11 grouped checks cover empty/full/wrapped/mixed
  queue recovery, retained control ordering, repeated recovery sequences,
  scanner backlog/overflow boundaries, concatenated lifecycle frames, stale
  partial RX invalidation and renderer/electrical feedback semantics.
- Python utility/schema/workflow tests are included as four CTest targets and
  passed. Manifest, generated mapping/calibration/fixture freshness and pinned
  upstream verification all passed during configure.
- `nix flake check path:.`: passed on x86_64-linux; aarch64-linux was omitted as
  incompatible on this host.
- RP2040 Release diagnostic and production builds: passed with Pico SDK 2.1.1.

Pre-commit resource sizes were:

| profile | text | data | BSS | largest compiler-reported frame |
|---|---:|---:|---:|---:|
| diagnostic | 174,028 | 0 | 10,632 | 1,376 bytes (main) |
| production | 167,276 | 0 | 19,992 | 264 bytes (main) |

The final post-commit sizes and UF2 hashes must be regenerated because build
identity embeds the Git revision. Physical USB, scan jitter, electrical output,
target stack high-water, harness mapping and illumination remain **NOT RUN**.
