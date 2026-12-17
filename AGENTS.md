# ADSBin development instructions

Read [architecture](docs/ARCHITECTURE.md), [roadmap](docs/DEVELOPMENT_ROADMAP.md), [security policy](docs/SECURITY_POLICY.md), [performance baseline](docs/PERFORMANCE_BASELINE.md), [benchmark results](docs/BENCHMARK_RESULTS.md), [hardware validation](docs/HARDWARE_VALIDATION.md) and [third-party ledger](THIRD_PARTY.md) before changing firmware.

## Workflow
- Check git status, current branch, PR state and exact baseline SHA. Preserve unrelated edits; never reset, force-push or merge without operator authorization.
- Finish PR #31 acceptance before starting advanced demodulation. After merge, branch from the actual merged main SHA as feature/advanced-demodulation. Explore all seven priorities in one coordinated PR, with independently testable changes and a baseline control.
- Use the repository as source of truth. Reuse existing native replay and regression harnesses. Keep changes reviewable; record exact commands, results, failures, and untested assumptions.
- ESP-IDF 6.0.3, ESP32-P4 revision >=3.01; validate LAN, VPN and maintenance profiles. Run the existing CI host and native regressions before proposing merge.
- Prefer bounded processing, fixed-point arithmetic where beneficial, no allocations or blocking network operations in the RF hot path. Preserve sample continuity, queue behavior and Beast timestamp semantics. No silent false acceptance tradeoffs.
- Read THIRD_PARTY.md before inspecting or adapting reference code. Preserve notices. No incompatible copyleft-derived firmware code; use independent specifications or compatible sources. External tools may be benchmarked separately.
- Never write real credentials, deployment addresses, receiver coordinates, SDR serials, private captures or raw support logs into tracked files, commits, PRs or CI artifacts.
- Local workspace builds and tests are allowed within operator-granted permissions. Ask before flashing hardware, opening serial sessions that may reset the board, accessing production hosts, changing firewalls, erasing storage, programming eFuses or modifying C6 firmware. No unrestricted shell/network access is required.
- Do not add HTTPS, ForeFlight/GDL90 functionality, hardware-backed credential security or a generic C6 flash as part of the demodulation phase.

## Commands
Use an activated ESP-IDF shell. The authoritative CI sequence is [.github/workflows/remote-build.yml](.github/workflows/remote-build.yml). See [hardware validation](docs/HARDWARE_VALIDATION.md) for local commands. Host C tests require a suitable native compiler. Never report a test as passed unless executed or verified in CI.
