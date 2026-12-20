# MLAT timestamp-integrity investigation (diagnostics only)

Branch: `diagnostics/mlat-timestamp-integrity-20261128`, based on the unmerged adaptive-clock PR #19. **No production deployment or MLAT qualification.**

## Findings from the running experiment, 2026-11-27/28

- Experimental PiAware reports Beast input with a 12 MHz clock, accepted aircraft messages, and a connected MLAT client.
- FlightAware server reports `not synchronized with any nearby receivers` throughout the captured 15-minute status intervals, including when 8/8 Mode S and 7/7 ADS-B aircraft were used.
- A separate Python Beast bridge stalled and interrupted feeding around 09:05–09:17 EST on Nov 28. Exclude this interval and subsequent reconnect warmup from timestamp/MLAT conclusions.
- The 5-minute calibrated clock drift was -0.0146% (-44 ms / 300 s); 10-minute drift was +0.01545% (+92.6 ms / 599.5 s). These measurements **cannot** certify per-frame time of arrival.
- 1-second arrival-time comparisons on DietPi showed tens of milliseconds of spread. Network and host buffering contaminate those observations; they do **not** measure RF timestamp jitter.

## Historical audit of the retired experiment

`components/usb_rtlsdr/usb_rtlsdr.c`:

1. `rtl_set_sample_rate()` programs the resampler for the requested rate. Confirm the actual programmed ratio and the SDR oscillator model. Do not confuse requested SDR ADC output sample rate with rate of samples *delivered over USB*.
2. `bulk_in_cb()` increments `mlat_sample_index` by IQ pairs present in each completed USB transfer (even if the software demod ring later overflows). This preserves ordering of *received* pairs, but cannot detect pairs silently lost upstream in the RTL-SDR hardware FIFO.
3. The experiment smoothed ten-second USB arrival windows and reanchored its clock at rate changes.
4. At nominal 2,000,000 samples/s, 1 sample = 6 Beast ticks = 0.5 microseconds. At an inferred 1,794,000 samples/s, 1 received sample is instead assigned about 6.69 ticks. If the SDR hardware genuinely samples at 2 MS/s but discards unseen samples, treating the received stream as continuous at 1.794 MS/s assigns incorrect timestamps to individual messages.
5. USB callbacks include scheduling delay. Keep the sample origin independent of delivery time.

## Acceptance / decision criteria

- The experimental FlightAware MLAT client must *directly* report sustained synchronization and continued contributions, not only the website's green label.
- The bridge must run without reconnect accumulation and feeding gaps during the evaluation interval.
- Recorded timestamp residuals must be evaluated against a simultaneous, independent RF reference; acceptable error tolerance must be established for the actual MLAT network before declaring success.
- If USB delivery cannot preserve all sample intervals or reveal dropped hardware samples, stop using throughput-derived sample time for MLAT, even if it shows good average drift.

## USB transfer-pipeline instrumented build (PR #22)

The source implementation keeps the existing single-submitted-URB behavior, IQ ring handling, adaptive MLAT clock, and Beast forwarding unchanged. An optional trace line is emitted once per existing 10-second `usb_cbtime` report:

```
usb_pipeline: slot=0 active_min=1 active_max=1 wait_avg_us=... wait_max_us=... wait_n=... callback_avg_us=... callback_max_us=... callback_n=... full=... short=... status_other=...
```

Definitions:

- `active_min/max`: number of submitted USB URBs observed at callback entry. An allocated pool of 8 does **not** mean 8 were submitted; `submit_urbs()` currently submits just 1.
- `wait_avg/max_us`: wall-clock delay from successful transfer submit returning to the next USB completion callback entry. Includes USB fill time, host controller servicing, task scheduling; not an RF timestamp.
- `callback_avg/max_us`: callback entry until the current transfer's resubmit call returns; includes the existing IQ copy, statistics lock, and submit overhead.
- `full/short`: number of completed URBs matching/falling below the configured transfer size during this 10-second interval.
- `status_other`: completion statuses outside COMPLETED, NO_DEVICE, STALL, CANCELED.
- The sum of wait and callback times should approximately match the existing callback-entry spacing in normal, single-URB continuous operation; differing sample counts, first intervals and scheduling may cause small discrepancies.

**Limits**: These counters can locate host-side delays or underutilization but cannot, by themselves, prove whether the RTL2832U lost IQ samples internally. No instrumented build has yet been compiled/flashed/tested on the board.

## Version 1.0 decision

The USB change preserves split pairs and invalidates carry on each unknown gap. Do not sort, retime or synthesize elapsed samples. At 2 MS/s each pair represents 0.5 microseconds or six 12 MHz ticks. Compare modulo 2^48 and separate invalid or disabled zero stamps, wrap, reconnects and acquisition resets. No reproducible recurring reversal was established. A feedback transport failure leaves state unknown independently of aircraft count. Check the single-board procedure in [hardware validation](HARDWARE_VALIDATION.md).
