# Firmware architecture

Firmware `0.1.0` targets the RP2040 Pico SDK with CMake and USB CDC ACM. The
portable core has no steady-state allocation requirement; board identification,
raw input snapshots, debounced digital state, quadrature state, optional
switches, logical illumination, USB transport/host state and diagnostics are
separate interfaces. GPIO code never assigns PAGE, TRACK, SOLO or musical
meaning. HW-006A pins upstream `neurogenic` revision
`5f94323acff8a78059c05a4e1e508a6a7e0ced44`, vendors the dependency-free wire
header with SHA-256/license verification, and exercises it through a portable
fixture codec. Upstream remains normative; no production binary endpoint or
proposed extension is enabled here. HW-002 adds the
portable scanner, fixed event queue, independent debounce, quadrature counters,
Pico GPIO backend and bounded diagnostic parser described in `INPUT_SCANNING.md`.

One bounded scan asserts shared `/PL` for a simultaneous snapshot, then clocks
up to the longest 24-bit chain while sampling nine independent returns. Shorter
chains ignore later clocks. A fixed per-input integrator/deadline debounce and
quadrature state table consume snapshots; no unbounded event queue is allowed.
The baseline schedule target is one scan transaction per 250 µs with fixed
buffers, but this is a design value, not a measured physical rate. Snapshots,
pressed-state bitmaps and host generations reconcile held buttons and lost
releases after USB reconnect. Invalid quadrature jumps increment diagnostics.

`SharedBus` is the sole owner of `SCAN_CLK`. A TLC transfer blanks outputs,
shifts exactly 288 MSB-first grayscale bits with clock idle low, latches once,
re-snapshots inputs, then unblanks and releases ownership. No scan overlaps it,
and ownership failure occurs before any clock or latch event. Startup keeps
BLANK asserted until a complete capped frame exists. At a conservative 1 MHz
software clock, the maximum planned interruption is 300 µs including latch and
recovery; measure and revise it on hardware.

Illumination is represented as hue, normalized brightness, operational state,
global brightness and gamma separately from physical output. Pure helpers map
8-bit perceptual values to 12-bit PWM and estimate current. Hardware SK6812 and
TLC drivers are deferred to HW-003.

The budget model assumes up to 20 mA per SK6812 color and 20 mA per encoder
channel, sums PWM-weighted channel duties, defaults global brightness to 24/255
at boot, and caps the modeled LED load at 900 mA. Diagnostics and animations
use the same budget. This deliberately leaves regulator and logic margin. PWM
averages do not model LED tolerances, switching peaks, wiring loss, regulator
thermal behavior or synchronized PWM phases; software limiting never replaces
electrical and thermal validation.

## HW-003 illumination authority

Logical RGB/brightness state publishes complete immutable electrical frames. The pure stage applies global brightness, gamma and one combined Q12 current scale before the driver split. SK6812 uses a two-buffer PIO/DMA publisher; TLC5947 uses the scanner's single shared-clock owner and a complete 288-bit transaction. Diagnostics use the same authority and cannot bypass the limiter. Physical identities remain separate from musical semantics.

HW-004 inserts one portable renderer before that authority: explicit semantic RGB/state, normalized perceptual magnitude, wrap-safe temporal envelope, 40 ms interpolation, Q8 physical calibration, gamma, PWM and finally combined current limiting. The host owns musical semantics; the firmware never derives them from physical position.

HW-005 firmware 0.4.0 layers diagnostic-v1 identity over the same production
paths. Generated manifest/harness/calibration SHA-256 values and CMake source,
dirty-state and SDK metadata make reports traceable without timestamps. Fixed
buffers remain bounded; the host persists evidence and firmware writes no
configuration to flash.

## Protocol conformance boundary

`protocol/upstream.lock.json` is the reproducible dependency record. CMake and
CI fail when the vendored header or generated fixture header is stale. The
diagnostic firmware remains a permanent text-only build; HW-006C should add a
separate production binary target only after the host commits an approved
contract. Musical normalization and operational color stay host-owned, while
firmware calibration, gamma, interpolation, limiting and physical scheduling
stay firmware-owned.

## HW-006C production session

The portable production protocol layer uses fixed frames, a 536-byte parser and
a 32-frame transmit queue. Negotiation, canonical inventory, host generation,
snapshots, event suppression, heartbeat replacement and LED_RENDER validation
are transport-independent. Scanner state is authoritative; reconciliation
never synthesizes a press. Replacement clears queued frames and renderer
targets before the next host refresh.

The `neurogenic_controller` target remains standalone text diagnostics. HW-007
connects `neurogenic_controller_production` to a dedicated TinyUSB CDC binary
endpoint with 256-byte TinyUSB FIFOs, a 536-byte resynchronizing decoder, one
268-byte active TX frame and the existing 32-frame session queue. Work per loop
is capped at 64 RX bytes, four decoded frames, 64 TX bytes and 16 input events.
Partial writes retain their suffix; session epochs invalidate stale partial
output and renderer work.

HW-007A makes recovery compaction a stable in-place ring operation. Protocol
and transport work frames live in their owning static objects rather than on
the 2 KiB core-0 stack. A monotonic input boundary connects session recovery to
the scanner event queue: replacement and authoritative reconciliation discard
only events owned by the previous boundary. Lifecycle frames may carry valid
new-session frames behind them in one USB transfer, while asynchronous epoch
changes reset both the decoder and TinyUSB staged RX. All epoch changes clear
staged TX.

Production controls are generated from manifest connectivity plus the
explicitly unapproved reference mapping. Current debounced state refreshes the
authoritative bitmap every scan. Recovery snapshots have control-plane
priority and remain pending across TX pressure. Baseline pixels and optional
TLC destinations share the calibrated renderer/current limiter. A build-time
commissioning gate keeps production physical illumination off by default.
Host LED_RENDER brightness is already final perceptual brightness; firmware
does not reapply DIM or assigned-minimum semantics. Calibration, gamma, global
brightness and the combined electrical limiter remain firmware-owned.
