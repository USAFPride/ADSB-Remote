# ADSB-Remote development roadmap

## Version 1.0.0, initial production release

PR #31 merged at 8f4dd2c41138be0b854e318ff25fb570bdefaa43 and remains the historical [benchmark](BENCHMARK_RESULTS.md). Use published v1.0.0 at `382ff8bd52d515e2c5f29a3bf09f5a635f98e3ab` as the [cleanup control](LEGACY_REMOVAL.md). OpenVPN implementation is suspended until the cleanup PR is reviewed and merged.

## Closed advanced demodulation research

| Priority | Work | Evidence required |
|---|---|---|
| 1 | Identical IQ replay against baseline, original antirez/dump1090, Adafruit and readsb where input compatibility permits | Reproducible corpus, exact versions and settings, message-level comparisons |
| 2 | Optimize preamble detection and rejection | Candidate count, sensitivity, false acceptance, cycles |
| 3 | Confidence-weighted bit recovery | Recovery gain by signal level and DF, strict validation |
| 4 | Three-tap pulse modeling | Timing/noise sweep and measured cost |
| 5 | Budgeted Viterbi recovery | Selective invocation, bounded work and candidate validation |
| 6 | Investigate 2.4 MS/s | USB/DSP throughput, sustained timing and MLAT integrity |
| 7 | Multi-phase bit slicing | Phase sweep, recovery gain, physical timestamp preservation |

The table records the original research questions. Keep the replay tools, aggregate evidence and separate research archives. Close the implementation track. Reject adaptive detection and direct write. Defer confidence, three-tap, Viterbi, multi-phase, readsb and 2.4 MS/s. The best unconfirmed gain was one event in 9,932.

Reopening requires new evidence. Require 100% control retention and no additional incorrect or duplicate events. A decoder efficiency proposal needs at least 5% repeatable processing savings on target. Additional complexity needs independently supported reception gains of at least 5% for at most 5% added cost. Preserve timing and queue behavior.

Keep the 1090 MHz decoder and USB conversion unchanged. The factory C6 warning remains open. Defer MLAT ordering changes, HTTPS and hardware-backed credential protection. The throughput clock experiment is closed. Web firmware uploads are retired.

## Version 1.1.0

After the cleanup merges, resume OpenVPN client development from the reviewed main line. Continue supporting WireGuard and direct Beast TCP. Test client connections against a Ubiquiti EdgeRouter X. A successful tunnel alone cannot establish forwarding or timestamp integrity. Keep abandoned research and board experiments archived.

After OpenVPN, focus on maintenance, security updates and confirmed defect corrections.
