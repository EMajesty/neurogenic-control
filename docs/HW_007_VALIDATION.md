# HW-007 validation

HW-007 starts at controller commit
`834570d159f056b3306c10ba7d94ff71a8bf43c1` and retains the normative
NEUROGENIC contract at
`c163f6ea27a3bfbc6a15e19645a20305749f8688`.

## Correctness gate

- Baseline LED_RENDER resolves every illuminated baseline button/pad through
  the generated candidate mapping in 1.3 and 1.4. P1–P8 encoder destinations
  remain RGB-capability gated. DATA and unknown/nonilluminated IDs are rejected.
- Established sessions accept the host's recovery STATE_SYNC. Snapshots are
  rebuilt continuously from current debounced button states, not dequeued
  events. Held inputs are quarantined by the host and do not synthesize presses.
- TX sequence numbers are committed only with queue admission. Overflow purges
  stale input frames, gives the authoritative snapshot priority and retains a
  pending recovery state until admission. New input follows the admitted
  snapshot sequence.
- Generated connectivity replaces the production hardcoded bit arrays. The
  DATA shared input produces one Enter event. The full mapping is validated but
  remains explicitly unapproved.
- Replacement, RESET, disconnect and heartbeat timeout clear queues, parser
  state, interpolation/animation targets and pending transport suffixes. Invalid
  frames do not extend heartbeat lifetime. Context payloads emitted by the real
  baseline host are bounded and accepted without inventing local semantics.

## USB endpoint

The production target directly uses TinyUSB device CDC. It has no stdio and
emits no text. Prototype descriptors are VID:PID `cafe:4011`, manufacturer
`NEUROGENIC`, product `Reference Controller V2 (Production)`, interface
`Binary protocol 1.3/1.4`, and a Pico unique-ID serial. `0xcafe` is TinyUSB's
development VID, not a project-owned commercial allocation; assigning a
production VID/PID remains an explicit release gate.

TinyUSB RX/TX FIFOs are 256 bytes and endpoint packets are 64 bytes. Each
firmware iteration admits at most 64 RX bytes, four decoded frames and 64 TX
bytes. A 268-byte active encoded frame retains its unsent suffix; another frame
cannot interleave. Zero write availability is nonblocking. Session epoch
replacement discards the unsent suffix and clears TinyUSB's staged TX bytes;
the magic/CRC decoder resynchronizes any bytes already irreversibly transferred.
Scanner service, at most 16 input events, renderer and drivers remain bounded
and are serviced independently of host read progress.

## Interoperability and fault evidence

`upstream_host_interop_tests` links the actual pinned upstream
`neurogenic_engine` and its production `ControllerHost` to this repository's
actual `ProductionSession`. Five personalities passed: 1.3, 1.4 no options,
push-only, RGB-only and both. In each case the host validated inventory and
entered connected state. The test exercises baseline semantic page dispatch,
optional push acceptance, baseline pixels, optional TLC destinations, full
feedback convergence and a deliberately dropped input event followed by the
host's real in-session STATE_SYNC recovery.

The deterministic transport suite covers concatenation, one-byte
fragmentation, bad magic, CRC failure, maximum frame size, sequence wrap,
invalid heartbeat timeout, stale feedback replacement, authoritative lost
press/release recovery, TX pressure, zero availability, partial writes,
disconnect during an active frame and unsupported major. The portable smoke
codec separately tests fragmentation, concatenation, CRC and payload bounds.

## Build and resource result

Pre-commit Release artifacts were generated with pinned Pico SDK 2.1.1:

| Profile | text | data | BSS | UF2 bytes | pre-commit UF2 SHA-256 |
|---|---:|---:|---:|---:|---|
| diagnostic | 124,284 | 0 | 5,304 | 248,832 | `4f3b7893922624f83ceb9776aa4fdbcc64ce8d240f0e3e798a6ca0c1358d0fd7` |
| production USB | 166,292 | 0 | 19,448 | 332,800 | `435618fad0fea83553a57a159b985fe460ab8e41430b09e14090971b0387d86d` |

Production BSS includes the 8,724-byte 32-frame session queue, 2,120-byte
button state, 1,868-byte renderer, 1,552-byte input queue, 904-byte driver,
880-byte decoder/transport and TinyUSB FIFOs/endpoints. The linker reserves a
2,048-byte core-0 stack and a 4,096-byte core-1 scratch stack. Conservatively
counting both reserved stacks gives 25,592 bytes of bounded static/reserved RAM;
core 1 is not started. No steady-state protocol/scanner/renderer allocation is
required. Target stack high-water remains a physical/runtime measurement.

Native CTest currently has eight ordinary targets; the pinned-host build adds
one interoperability target. `transport_fault_tests` reports 18 deterministic
fault scenarios and the upstream target reports five personalities. ASan/UBSan,
Nix flake, final clean builds and post-commit hashes are recorded after the
final validation pass.

Validation commands and observed results before commit:

```text
python3 tools/verify_manifest.py --schematic-dir build/netlists
  PASS: six PCB netlists and fresh schematic exports; harness warning retained
python3 -m unittest discover -s tests -p 'test*.py' -v
  PASS: 22/22
ctest --test-dir build/hw007-host-make --output-on-failure
  PASS: 8/8
ASAN_OPTIONS=detect_leaks=0 ctest --test-dir build/hw007-asan --output-on-failure
  PASS: 9/9 including actual-host interoperability
nix flake check path:.
  PASS: x86_64-linux shells; aarch64-linux omitted as incompatible on this host
cmake --build build/hw007-pico
  PASS: diagnostic and production ELF/BIN/UF2/map
```

LeakSanitizer itself cannot run under this managed ptrace environment; the
ASan/UBSan binaries passed with leak detection disabled. The upstream 1.3 and
1.4 production protocol executables also passed directly. Physical tests were
not substituted for any of these software results.

Physical enumeration, GPIO/scan timing, electrical behavior, illumination,
thermal behavior and full instrument integration are **NOT RUN**. See the
[HW-008 checklist](HW_008_BRINGUP_CHECKLIST.md).

## HW-007A correction

The original HW-007 resource table did not account for an approximately
8.5 KiB automatic recovery-compaction array, and its core-1 reservation note
was inaccurate for the linked production image. HW-007A replaces compaction
with a stable in-place pass, moves bounded protocol work frames to explicit
object storage, establishes scanner-event ownership boundaries, hardens RX/TX
epoch invalidation and audits final perceptual feedback semantics. The actual
linker map reserves 2,048 bytes for core 0 and no nonzero core-1 stack because
core 1 is unused. Current evidence and corrected results are normative in
[HW-007A validation](HW_007A_VALIDATION.md).
