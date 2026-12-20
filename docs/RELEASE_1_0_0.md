# ADSB-Remote v1.0.0 release notes

Version 1.0.0 is the initial ADSB-Remote production release. ADSB-Remote was previously called ADSBin. The ESP32-P4 receives 1090 MHz samples from a single RTL-SDR at 2 MS/s, decodes them locally and forwards Beast data to a feeder. WireGuard is optional. A downstream service performs MLAT. See the [changelog](../CHANGELOG.md) and [evidence record](PRODUCTION_ACCEPTANCE.md#release-evidence-for-v100).

## Choose a profile

| Profile | Intended deployment |
|---|---|
| LAN | Trusted local receiver network without WireGuard |
| VPN | WireGuard forwarding with local management |
| Maintenance | WireGuard forwarding and the restricted remote management route |

All three report 1.0.0. Identify the profile by its artifact folder, digest and installation guide. Maintainers keep each matching ELF privately. Never choose a binary by version alone. Firmware project identifiers, diagnostic strings, the existing setup SSID and NVS keys retain their earlier names for compatibility. No configuration migration is part of the branding change.

## Compatibility and limitations

- Target the validated ESP32-P4 board configuration at 400 MHz with revision 3.01 or newer within the supported range, 16 MB flash and the existing partition table. The builds use ESP-IDF 6.0.3. No generic install or recovery procedure is approved.
- Keep the factory C6 firmware. The version warning and missing transport metadata remain unresolved. No C6 binaries or updater are distributed.
- RC2 operation was operator-reported for 23 hours without reboot with all expected services operational. Logging was incomplete. This is separate from hardware validation of these images.
- After unknown USB loss, clock validity may remain unavailable for that boot. Monitor recovery independently from sample processing. MLAT ordering changes remain deferred.
- Use plaintext HTTP only on trusted management paths. WireGuard does not add HTTPS. Physical credential protection and hardware-backed secrets remain deferred. Secure boot, flash encryption and signed web OTA are disabled in these profiles. Preserve the original access and network restrictions.
- No UAT, FIS-B, GDL90 or ForeFlight output is included. Experimental ground reception only. Read the [disclaimer](../DISCLAIMER.md).
- Preserve the [project license](../LICENSE.md), original copyrights, [third-party ledger](../THIRD_PARTY.md), all license texts and the dependency lock with each distribution. Review advisories and redistribution terms before publication.
