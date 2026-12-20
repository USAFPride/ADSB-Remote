# ADSB-Remote changelog

## 1.0.0 · initial production release

Changes since the PR #31 control include the RC2 hardening work and the public name change from ADSBin.

- Preserve IQ byte pairing on successful short reads. Quarantine ambiguous USB completions and restart through the existing FIFO recovery path after uncertain loss.
- Publish the saved station SSID only after committing its protected password. Reject incomplete credential state and harden recovery after interrupted saves.
- Tighten feedback parsing and add regression tests for stream boundaries, storage faults, recovery and historical replay.
- Retain the approved 1090 MHz decoder and 2 MS/s path. Close advanced demodulation and direct-write research without integrating either experiment.
- Lock dependencies and retain release notices. Use version 1.0.0 in LAN, VPN and maintenance firmware. Update public documentation and the dashboard while preserving internal compatibility and original attribution.

See [release notes](docs/RELEASE_1_0_0.md) for operational limits and [the roadmap](docs/DEVELOPMENT_ROADMAP.md) for the v1.1.0 OpenVPN plan.
