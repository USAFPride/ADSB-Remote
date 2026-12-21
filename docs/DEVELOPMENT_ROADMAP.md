# ADSB-Remote development roadmap

## Maintenance priorities

Maintain direct LAN and restricted WireGuard Beast forwarding. Prioritize reproducible defects, security fixes, dependency compatibility, recovery evidence and accurate operating instructions. No feature release is scheduled. Project-led OpenVPN development is abandoned. A community OpenVPN PR may be considered under the same requirements below, without a commitment to merge. Keep speculative settings, libraries and transport layers out of main.

## Community pull requests

- Describe the problem, affected profiles, minimal change and rollback strategy. Supply origin, redistribution rights, compatible licensing and required notices for all contributions and dependencies.
- Explain effects on authentication, secret storage, trusted HTTP management, public data, routing and recovery. Report security issues privately. Share only sanitized evidence.
- Identify the base and candidate revisions. Give reproduction steps, regression coverage and validation results including skipped checks. Use Quick for documentation, Development for code and Release for release candidates. Preserve CI coverage and require green CI before merge.
- For firmware, compare LAN, VPN and Maintenance image sizes, partition margin, RAM, stack, timing and loss under matched loads. Explain any growth. Preserve P4 revision 3.01+, factory C6, one 1090 MHz SDR at 2 MS/s, persistent settings, partitions and Beast timing. Document hardware gaps and follow [operator gates](HARDWARE_VALIDATION.md) before deployment.

## Version 1.0.0, initial production release

PR #31 merged at 8f4dd2c41138be0b854e318ff25fb570bdefaa43 and remains the historical [benchmark](BENCHMARK_RESULTS.md). Use published v1.0.0 at `382ff8bd52d515e2c5f29a3bf09f5a635f98e3ab` as the [cleanup control](LEGACY_REMOVAL.md).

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
