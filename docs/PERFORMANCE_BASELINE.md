# Performance baseline

Status as of 2026-12-12: provisional, not final release acceptance. Replace the baseline designation with the exact merged and hardware-tested SHA after PR #31 acceptance.

| Evidence | d7bace2 | 15f8c0e |
|---|---:|---:|
| Observation | Short serial capture (~144 s uptime) | Short startup capture |
| Sample rate | ~2 MS/s | ~2 MS/s |
| USB / DSP / Beast reported drops | 0 | 0 in reviewed windows |
| Average USB gap | 8.192 ms | 8.191–8.192 ms |
| Maximum observed USB gap | 9.453 ms | 9.134 ms in reviewed windows |
| Validated messages/s | 45.7–63.5 | 4.3–16.0 in reviewed windows |
| Free internal heap near end of reviewed windows | 179,659 B | 179,771 B |
| MLAT feedback | 11/11 successful | 10/10 successful at 138 s |
| Boot KDF self-test | Not separately measured | 12.559 s |
| Diagnostic wake delay | 14.153 s | 7.581 s; longest sleep 16.652 s |

These are operator-provided short hardware observations, not matched RF experiments. Different traffic prevents comparing message rates as sensitivity measurements. Zero reported drops is not proof of no hidden SDR FIFO losses. The 15f8c0e capture is not evidence for later map changes. The overnight result is pending.

CI: d7bace2 passed host/native tests and LAN/VPN/maintenance builds (run 49040262948). Latest observed PR head 6ccb144 passed CI (run 49042545785); hardware validation is not established here.

At 400 MHz a nominal 8.192 ms block permits 3,276,800 cycles on one core. Observed magnitude ~275k cycles and scan ~1.05M cycles per profiled block are indicative only; remaining cycles must also cover USB, interrupts and other unmeasured work. Measure actual worst-case utilization, not theoretical free cycles.

Record future baseline SHA, toolchain/dependency versions, board/SDR model (not serial), sample rate, gain, corpus hash, test duration, counters and CI link. Do not publish private captures or site metadata.
