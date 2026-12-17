# Decoder benchmark protocol and results

No controlled real-IQ comparative performance result is established yet. Do not fill missing results with estimates. Existing synthetic and native tests are useful regression evidence, not proof of superior sensitivity.

## Protocol
1. Freeze approved baseline SHA and exact candidate SHA. Record upstream comparator revisions, licenses, executable versions, settings and output normalization.
2. Record representative unsigned interleaved 8-bit IQ on a dedicated spare SDR, 1090 MHz. Keep captures private. Include weak/strong signals, quiet/noisy periods and heavy traffic. Hash captures locally; record nonidentifying corpus labels. Do not disrupt production feeders.
3. Run every compatible decoder on the identical byte stream at its actual supported sample rate. Original dump1090 is a 2 MS/s reference; readsb's typical RTL path is 2.4 MS/s. For incompatible rates use separately labeled native-rate tests or a documented resampling method with limitations; do not feed mislabeled data or treat separate live captures as paired.
4. Compare unique messages with time/DF/payload normalization, valid counts by DF, recoveries, known-truth misses and false acceptances. Independent decoder agreement is useful but not ground truth. Include synthetic noise, known injected frames, bit errors, phase/edge boundaries and mixed-signal cases. Track CRC/ICAO policy differences.
5. Run ablations and the combined candidate, record CPU time on host and cycles/pressure on P4 separately. Measure worst-case sustained throughput, memory, queue/drop behavior and timestamp continuity.
6. Keep gains, capture duration and processing options controlled. Use multiple captures and report variability. Report negative results and retain baseline fallback.

Existing tooling: [RF comparison](../tools/bench/native/RF_COMPARISON.md), [recovery acceleration](../tools/bench/native/RECOVERY_ACCELERATION.md), tools/bench/native/replay_iq.py and native regression scripts.

```sh
python tools/bench/native/replay_iq.py --self-test
python tools/bench/native/replay_iq.py <local-iq-path>
```

## Results ledger

| Comparison | Status |
|---|---|
| Approved ADSBin vs original antirez/dump1090 | Not measured on identical real IQ |
| Approved ADSBin vs Adafruit | Not measured |
| Approved ADSBin vs readsb | Not measured |
| Seven-priority candidate ablation | Not implemented or measured |
| 2.4 MS/s P4 sustained operation | Not validated |

For each run record date, revisions, corpus/rate, options, reference truth, valid count, misses, false accepts, CPU/cycles, drop counts and notes. Publish aggregate nonidentifying results only.

The [December reliability results](PRODUCTION_ACCEPTANCE.md#pr-31-extended-reliability-acceptance) measure live receiver continuity. Different aircraft populations and RF conditions preclude using the two soaks as a paired sensitivity or decoder accuracy benchmark.
