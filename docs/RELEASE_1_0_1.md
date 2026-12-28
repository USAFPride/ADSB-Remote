# ADSB-Remote v1.0.1 release notes

Version 1.0.1 records the December 28, 2026 accepted production changes. The December 28 hardware-accepted firmware was built before this version-number-only release preparation and is recorded separately in [production acceptance](PRODUCTION_ACCEPTANCE.md#december-28-default-setup-ap-password-acceptance). This is a source-only release: users compile the profile they select with ESP-IDF 6.0.3. Binaries built from this source have not been installed on production hardware.

## Changes

- New installations and physical factory resets use the WPA2 setup AP password `ADSBin!!`.
- Firmware upgrades preserve existing custom AP passwords and legacy generated credentials in the existing encrypted vault.
- The authenticated dashboard displays a prominent warning while the default AP password is active, with a direct link to System > Security. Setup does not require changing it.
- AP and administrator passwords remain independent. Existing password generation, visibility, copy and edit controls remain available.

## Build a profile

| Profile | Purpose |
|---|---|
| LAN | Trusted local network forwarding, without WireGuard support |
| VPN | WireGuard forwarding with local management |
| Maintenance | WireGuard forwarding with restricted remote web management |

Choose LAN, VPN or Maintenance to match the intended configuration, then follow the standard profile build instructions in [WireGuard validation](WIREGUARD_VALIDATION.md). Use ESP-IDF 6.0.3 and the checked-in dependency lock. The resulting application filename is `adsbin.bin`. Preserve the matching ELF for diagnosis. Build output checksums identify locally produced artifacts; this source release does not supply compiled binaries or binary checksums.

The standard profile builds validate configuration fingerprints, dependency locks and partition layout. These locally built, newly versioned binaries are distinct from the December 28 hardware-accepted application. Do not infer hardware acceptance from successful builds.

## Hardware and recovery status

The December 28 accepted Maintenance image passed ten operator-reported functional checks, including application-only installation, full-slot readback, startup validation, password persistence and warning behavior, iPhone connectivity, local and WireGuard dashboard access, Beast forwarding, MLAT synchronization, and stable USB reception. Fresh installation and factory-reset behavior have automated regression coverage but were not tested on the production receiver. Existing deferred soak, recovery and factory C6 findings remain in force.

No generic flash procedure is approved. Follow the board-specific [hardware validation gates](HARDWARE_VALIDATION.md) and the previously accepted application-only procedure. Preserve bootloader, partition table, NVS, credentials and slot tail data. Never factory-reset the production receiver as part of this release.

## Compatibility and limitations

The target is the validated ESP32-P4 board configuration, silicon revision 3.01 or newer within the supported range, 400 MHz, 16 MB flash and existing partition table. Keep the factory ESP32-C6 firmware. HTTP management is not encrypted and must remain on trusted paths. Hardware-backed credential protection, secure boot, flash encryption and signed web OTA remain deferred. No UAT, FIS-B, GDL90 or ForeFlight output is included.

The source repository includes `LICENSE.md`, `THIRD_PARTY.md`, the complete `licenses/` directory and the exact `dependencies.lock`. Preserve all original notices and license texts when redistributing source or locally built firmware.
