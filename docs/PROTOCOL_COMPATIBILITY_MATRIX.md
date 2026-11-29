# Protocol compatibility matrix

This matrix is normative at upstream revision
`c163f6ea27a3bfbc6a15e19645a20305749f8688`. HW-007 connects the hardened
portable minor-1.3/1.4 state machine to production TinyUSB CDC. Physical USB
enumeration remains NOT RUN.

| Host | Controller | Negotiated result |
|---|---|---|
| 1.3 | baseline | Exact 1.3: 67 controls, six-byte inventory, 13-byte snapshot |
| 1.3 | extended | Controller selects 1.3; pushes and encoder RGB are suppressed |
| extended | baseline | Host accepts 1.3 and exposes no optional facilities |
| extended | extended, push only | Validate push inventory; accept push events and suffix bitmap only |
| extended | extended, RGB only | Validate RGB-destination inventory; baseline input snapshot remains exact |
| extended | extended, both | Validate both records independently and enable both namespaces |
| extended | unknown capability bits | Mask unknown bits; never infer a namespace or behavior |
| extended | advertised option with wrong/missing inventory | Host rejects that negotiated session as incompatible; no optional traffic |
| any | unsupported major | Reject before inventory/session creation |
| any | malformed reply/capabilities/inventory | Reject negotiation; clear connection-local state |

The controller must select a mutually supported minor rather than replying 1.4
to a 1.3 HELLO. Current upstream 1.3 rejects a selected minor above its maximum,
so this downgrade is essential. A failed 1.4 optional-inventory validation is
not silently reinterpreted in the same session; an explicit fresh 1.3
negotiation may establish baseline mode.

Capabilities are independent. Push support never implies encoder illumination,
and encoder illumination never expands the input inventory. Unknown bits are
preserved only for diagnostics and are otherwise ignored. Baseline identities,
fingerprint, bitmap interpretation, sequence rules and generation rules remain
unchanged in every row.

## Failure matrix

| Condition | Required result |
|---|---|
| Bad magic, length, major or CRC | Decoder rejects and counts the frame |
| Unsupported message type | Ignore/count; no state transition |
| Invalid control or destination | Reject message; do not alias another identity |
| Duplicate input sequence | Drop duplicate |
| Controller input sequence gap | Host retains its generation, quarantines held controls and requests an in-session authoritative snapshot |
| Host-to-controller sequence gap | Controller invalidates the session and requires a fresh HELLO |
| Stale generation | Drop input and retain reconciliation requirement |
| Input overflow | Expose overflow and request authoritative snapshot |
| Feedback overflow | Retain newest desired state and converge on refresh |
| USB loss or heartbeat timeout | Cancel session, animation and queued feedback |
| New session | Clear old RX/TX/render work before full-state publication |

Actual pinned-host software interoperability passes all five supported
personalities. This is byte/session interoperability evidence, not physical USB
or manufactured-controller acceptance.
