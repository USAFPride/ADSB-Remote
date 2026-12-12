# Recovery and ESP32-P4 acceleration evaluation

Default phase budget charges only a phase correction that passes the existing
eligibility test, not a rejected preamble. An independent check budget limits
the total number of attempts to n/32 per block (scaled under pressure).
The previous budget is available with ADSBIN_PHASE_BUDGET_ELIGIBLE=0.
Reserved direct-parity recovery and weak DF11 previous-symbol retry remain
opt-in. DF20/21 weak-bit recovery remains opt-in.

Native replay compares all options on identical synthetic clean, weak-amplitude
and noise inputs. This is not a substitute for real RF capture or false-positive
testing against an independent decoder. No real capture is committed.

P4 SIMD feasibility: candidate kernels are PPM subtraction/absolute difference,
horizontal contrast reduction, and packed IQ centering. LUT gathers are not
naturally contiguous vector operations; the existing unrolled scalar table
path remains the baseline. Any optimized kernel needs bit-exact checks,
alignment/tail handling, and actual cycle measurements on the P4. No target
SIMD code is enabled until the installed compiler and instruction set have
been verified. No higher sample-rate or USB changes.
