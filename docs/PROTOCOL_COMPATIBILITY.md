# Protocol compatibility

The baseline is exactly NEUROGENIC controller protocol 1.3 at upstream commit
`5f94323acff8a78059c05a4e1e508a6a7e0ced44`: identity
`neurogenic.reference-controller-v2`, 67 controls and fingerprint
`0x3256434e`. The firmware skeleton exposes versioned identity over CDC but does
not yet claim full framing or negotiation conformance.

HW-002's bounded text CDC diagnostics are deliberately not the binary protocol
and must not share a production binary stream. No identity, inventory,
fingerprint or wire version changed.

Compatible mode reports the 58 established buttons and nine encoders only.
Eight PEL12T push switches and encoder illumination destinations are physical
capabilities without protocol-1.3 identities. They remain suppressed except in
raw standalone diagnostics. A future host-coordinated extension must negotiate
a distinct capability and inventory, stable push and illumination identities,
counts, fingerprint, feedback behavior and fallback. It must not reinterpret
an existing wire ID or unilaterally increment a protocol number here.

HW-004 implements local rendering/calibration facilities exercised only through bounded standalone diagnostics. It does not claim that protocol 1.3 transports the added operational/calibration representation and does not advertise a new capability. The host remains authoritative for RGB, normalized magnitude and operational meaning; future negotiation must coordinate any richer representation.

HW-005 diagnostic version 1 is CDC text, not protocol 1.3 framing. HW-006A
audits the actual upstream codec/session at the pinned revision, vendors its
dependency-free header with hash and license verification, and adds executable
baseline fixtures. The independently negotiated push and encoder-RGB proposal
retains exact 1.3 fallback; it remains provisional and is not advertised by
firmware. See `PROTOCOL_EXTENSION_SPEC.md` and
`PROTOCOL_COMPATIBILITY_MATRIX.md`.

HW-006B approved the extension at upstream
`c163f6ea27a3bfbc6a15e19645a20305749f8688`. HW-006C now vendors that exact
header and both normative fixture files, implements a bounded controller-side
1.3/1.4 session, optional pushes and encoder LED_RENDER destinations, and
builds a text-free production transport stub. The diagnostic CDC target is
unchanged. A real production USB endpoint and interoperability remain HW-007.
