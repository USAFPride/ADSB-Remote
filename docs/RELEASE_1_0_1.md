# ADSB-Remote v1.0.1 release notes

Version 1.0.1 packages the December 28, 2026 accepted production changes. The December 28 hardware-accepted firmware was built before this version-number-only release preparation and is recorded separately in [production acceptance](PRODUCTION_ACCEPTANCE.md#december-28-default-setup-ap-password-acceptance). The binaries distributed with v1.0.1 are newly built artifacts; they have not been installed on production hardware.

## Changes

- New installations and physical factory resets use the WPA2 setup AP password `ADSBin!!`.
- Firmware upgrades preserve existing custom AP passwords and legacy generated credentials in the existing encrypted vault.
- The authenticated dashboard displays a prominent warning while the default AP password is active, with a direct link to System > Security. Setup does not require changing it.
- AP and administrator passwords remain independent. Existing password generation, visibility, copy and edit controls remain available.

## Profiles and artifacts

| Profile | Purpose |
|---|---|
| LAN | Trusted local network forwarding, without WireGuard support |
| VPN | WireGuard forwarding with local management |
| Maintenance | WireGuard forwarding with restricted remote web management |

The downloadable package contains one application binary per profile, SHA-256 checksums, installation guidance, and the required project and dependency license materials. Use only the profile matching the intended configuration. The application filename remains `adsbin.bin`; verify its checksum before use. Preserve the matching ELF privately for diagnosis.

Builds use ESP-IDF 6.0.3 and the existing dependency lock and partition layout. These release binaries are newly versioned and are distinct from the December 28 hardware-accepted application. Do not infer hardware acceptance from successful builds.

## Hardware and recovery status

The December 28 accepted Maintenance image passed ten operator-reported functional checks, including application-only installation, full-slot readback, startup validation, password persistence and warning behavior, iPhone connectivity, local and WireGuard dashboard access, Beast forwarding, MLAT synchronization, and stable USB reception. Fresh installation and factory-reset behavior have automated regression coverage but were not tested on the production receiver. Existing deferred soak, recovery and factory C6 findings remain in force.

No generic flash procedure is approved. Follow the board-specific [hardware validation gates](HARDWARE_VALIDATION.md) and the previously accepted application-only procedure. Preserve bootloader, partition table, NVS, credentials and slot tail data. Never factory-reset the production receiver as part of this release.

## Compatibility and limitations

The target is the validated ESP32-P4 board configuration, silicon revision 3.01 or newer within the supported range, 400 MHz, 16 MB flash and existing partition table. Keep the factory ESP32-C6 firmware. HTTP management is not encrypted and must remain on trusted paths. Hardware-backed credential protection, secure boot, flash encryption and signed web OTA remain deferred. No UAT, FIS-B, GDL90 or ForeFlight output is included.

Distribute `LICENSE.md`, `THIRD_PARTY.md`, the complete `licenses/` directory and the exact `dependencies.lock` with firmware. Preserve all original notices and license texts.
