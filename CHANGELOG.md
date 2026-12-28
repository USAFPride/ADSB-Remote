# ADSB-Remote changelog

## 1.0.1 ? December 28, 2026

- Use `ADSBin!!` as the WPA2 setup AP password on fresh installations and factory resets; preserve saved and legacy generated AP passwords on upgrades.
- Warn authenticated dashboard users while the default AP password is active, with a direct link to System > Security. Password changes remain optional during setup.
- Record the December 28 hardware acceptance results. Fresh-installation and factory-reset behavior passed automated regression coverage but remains untested on production hardware.
- Retain existing Maintenance, WireGuard, remote web management, Beast forwarding and MLAT behavior.

## Unreleased

- Simplify the single 1090 MHz receiver and aircraft table. The map retains position filtering, age, relative geometry and altitude type.
- Remove optional power and traffic LED patterns. Keep the one-second temperature watchdog, peak, warnings and serial health.
- Remove USB-throughput timestamp calibration, its diagnostic rate and the web firmware update panel, routes and trial code. Keep sample-count timing, the partition layout and local serial recovery gates.
- Replace redundant Windows build and flash helpers with the validated profile procedure. Review the [engineering evidence](docs/LEGACY_REMOVAL.md) before hardware work.

## 1.0.0 · initial production release

Changes since the PR #31 control include the RC2 hardening work and the public name change from ADSBin.

- Preserve IQ byte pairing on successful short reads. Quarantine ambiguous USB completions and restart through the existing FIFO recovery path after uncertain loss.
- Publish the saved station SSID only after committing its protected password. Reject incomplete credential state and harden recovery after interrupted saves.
- Tighten feedback parsing and add regression tests for stream boundaries, storage faults, recovery and historical replay.
- Retain the approved 1090 MHz decoder and 2 MS/s path. Close advanced demodulation and direct-write research without integrating either experiment.
- Lock dependencies and retain release notices. Use version 1.0.0 in LAN, VPN and maintenance firmware. Update public documentation and the dashboard while preserving internal compatibility and original attribution.

See [release notes](docs/RELEASE_1_0_0.md) for operational limits and [the roadmap](docs/DEVELOPMENT_ROADMAP.md) for current maintenance priorities.
