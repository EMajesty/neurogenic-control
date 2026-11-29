# HW-008 physical USB and harness checklist

Physical acceptance is **NOT RUN**. Use a current-limited supply and remove
power before every cable change.

1. Flash `neurogenic_controller.uf2`; verify the text diagnostic identity with
   the brain board on USB only.
2. Record 3.3 V, then apply the intended external 12 V input with a conservative
   current limit. Record 5 V, idle current and regulator temperature. Stop for
   unexpected current, heat, odor, rail collapse or repeated resets.
3. With power removed between stages, attach one module at a time. Walk raw
   bits and compare them with `REFERENCE_CANDIDATE_MAPPING.md`; record every
   cable/port observation. Do not treat a constant lane as presence detection.
4. Verify DATA A/B and that both SW4 and the shaft push produce one Enter bit.
   Verify all contextual A/B pairs and active-high pushes.
5. Assemble the complete powered-off harness. Run the guided diagnostic input
   and stress workflow; record scan interval, missed deadline, quadrature and
   shared-clock counters.
6. Flash `neurogenic_controller_production.uf2`. Confirm USB VID:PID
   `cafe:4011`, product `Reference Controller V2 (Production)`, and a Pico
   unique-ID serial. Run `neurogenic_production_smoke.py --device ... info`,
   reconnect, snapshot and monitor tests. Production physical illumination is
   still compiled off by default.
   Instrument the core-0 stack with a fill pattern/high-water probe before
   stress testing; record the minimum remaining bytes during fragmented USB,
   queue recovery, scanner load and TinyUSB interrupt activity. Stop if the
   2,048-byte reservation is approached or its guard is disturbed.
7. Run the actual NEUROGENIC host at upstream revision
   `c163f6ea27a3bfbc6a15e19645a20305749f8688`. Verify 1.3 fallback, 1.4
   inventory, baseline controls, optional pushes, gap recovery, heartbeat,
   host restart and controller restart. Record USB traces and lost-event counts.
8. Only after rail, chain and current checks, deliberately rebuild with
   `-DNEUROGENIC_PRODUCTION_ILLUMINATION_COMMISSIONED=ON`. Begin all-off, then
   one low-brightness pixel and one TLC channel. Verify chain order and RGB
   channels. Stop for any mismatch or unsafe measurement.
9. Measure USB enumeration/reconnect behavior, 2–8 kHz scan jitter during USB
   and LED load, TLC clock/latch timing, SK6812 timing/reset, supply droop,
   representative current and regulator temperature.
   Include repeated in-session STATE_SYNC, scanner-event overflow, TX
   backpressure, heartbeat timeout, HELLO plus following frames in one USB
   transfer, and disconnect during partial RX/TX. Verify no stale press/release
   follows a recovery snapshot and no partial old frame crosses the boundary.
10. Approve or revise the candidate harness and calibration as separate,
    reviewed configuration changes. Never convert missing evidence to PASS.
