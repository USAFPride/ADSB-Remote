# Closed USB timing experiment

PR #19 evaluated a smoothed USB arrival rate as a substitute for the nominal SDR sample rate. Buffering, scheduling and invisible FIFO losses can change the arrival rate independently of the oscillator. Long-window drift therefore could not validate individual arrival times. The experiment was removed. See the [historical observations and decision](MLAT_TIMESTAMP_INTEGRITY.md) and the original record at v1.0.0 for traceability.
