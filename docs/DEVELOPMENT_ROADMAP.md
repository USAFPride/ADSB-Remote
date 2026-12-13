# Development roadmap

## Current release gate

PR [#31](https://github.com/USAFPride/ADSBin/pull/31) is open as of 2026-12-12. Finish overnight soak, latest map validation, boot crypto self-test optimization (do not weaken authentication), production logging controls, privacy/provenance review and consolidated acceptance before merge. The C6 version warning is a documented unresolved caveat; no blind upgrade. Hardware-backed security is deferred. Record final merged SHA and hardware results before using it as the next baseline.

## Advanced demodulation: one coordinated PR after approval and merge

| Priority | Work | Evidence required |
|---|---|---|
| 1 | Identical IQ replay against baseline, original antirez/dump1090, Adafruit and readsb where input compatibility permits | Reproducible corpus, exact versions and settings, message-level comparisons |
| 2 | Optimize preamble detection and rejection | Candidate count, sensitivity, false acceptance, cycles |
| 3 | Confidence-weighted bit recovery | Recovery gain by signal level and DF, strict validation |
| 4 | Three-tap pulse modeling | Timing/noise sweep and measured cost |
| 5 | Budgeted Viterbi recovery | Selective invocation, bounded work and candidate validation |
| 6 | Investigate 2.4 MS/s | USB/DSP throughput, sustained timing and MLAT integrity |
| 7 | Multi-phase bit slicing | Phase sweep, recovery gain, physical timestamp preservation |

Use antirez/dump1090 as permissive lineage and comparator; Adafruit and readsb as research/benchmark references subject to provenance review. No incompatible code incorporation. Develop all seven together, but isolate switches and ablation tests so poor approaches can be disabled independently. Compare combined implementation against untouched baseline. Preserve 2 MS/s fallback; 2.4 MS/s is not mandatory. Do not confuse a host benchmark with P4 cycle results.

Proposed branch: feature/advanced-demodulation, created from merged main only. Keep benchmark scripts and results in the same PR; store private IQ captures outside Git. Minimize hardware flash cycles by batching host validation. No arbitrary numerical improvement claims before controlled measurements.

## Acceptance

Demonstrate increased validated recovery on representative paired recordings without measurable false-positive regression, sustainable processing under high traffic/noise, no normal-operation USB/DSP/Beast drops, stable memory, unchanged timestamp integrity and MLAT behavior, and no provisioning/VPN/UI regression. Keep only changes that meet the criteria. See [benchmark protocol](BENCHMARK_RESULTS.md) and [hardware gates](HARDWARE_VALIDATION.md).
