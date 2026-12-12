# Production acceptance

The release uses a random per-device WPA2 setup AP credential. Obtain it locally by sending +APCODE over the physical UART. Do not include its output in support logs. Existing administration and upstream network credentials are preserved. Factory reset regenerates the setup credential. HTTP management remains trusted-network only; WireGuard protects the configured remote route. The reversible AES-GCM vault does not protect against physical flash extraction. Hardware-backed NVS key migration, secure boot and flash encryption require a separate board-specific backup and recovery validation; no eFuse programming is performed by this change.

## Hardware gates

- Verify configured device boots, upstream DHCP, dashboard login and Beast connection without re-entering saved settings.
- Verify setup AP rejects unauthenticated association, accepts the local UART credential, and permits authenticated provisioning. Verify invalid upstream credentials restore the previous network. Verify a fresh/reset unit can be claimed only through the protected AP; use a spare board or backed-up test device for reset.
- Disconnect and restore upstream Wi-Fi, then disable and restore the VPN peer. Check automatic reconnect, bounded queue handling, no stale replay, and local dashboard availability. Compare receiver and bridge counters; confirm PiAware MLAT synchronized using actual feeder status, not just a VPN handshake.
- Observe monotonic diagnostic intervals and report duration. A delayed task wakeup is not proof of RF loss; inspect USB, DSP and forwarding counters independently.
- Verify C6 firmware against the board vendor's exact revision and matching ESP-Hosted host protocol before any coprocessor update. Capture backup and rollback instructions first. Existing mismatch warning remains a release caveat until resolved. Do not flash a generic C6 image.
- Run overnight soak; inspect minimum and final heap, USB gaps, pressure, local and Beast drops, reconnects and timestamp continuity. Keep all deployment addresses, keys, credentials and receiver coordinates out of public artifacts.

## Hardware-backed credential storage gate (2D)

Selected candidate: ESP32-P4 HMAC-derived NVS XTS encryption. See Espressif's [P4 NVS encryption guide](https://docs.espressif.com/projects/esp-idf/en/v6.0.3/esp32p4/api-reference/storage/nvs_encryption.html). This can be used without full flash encryption. It is not equivalent to secure boot or protection against arbitrary code execution. Keep the existing 200,000-round PBKDF2 password policy. No HTTPS.

Do not enable default NVS encryption on the existing plaintext partition, and do not burn eFuses in ordinary development builds. The current partition contains settings and the reversible vault. Establish a private flash backup, verify the exact silicon and available key purposes using a read-only eFuse summary, and test migration on a spare board. A future encrypted partition layout must preserve OTA slots, verify all credential readbacks and reset behavior, and handle interruption without deleting the only working settings. Legacy plaintext storage and any backups remain sensitive even after logical deletion; rotate credentials after migration. A rollback procedure must account for irreversible eFuse changes. Do not publish backups, credentials, eFuse identifiers or deployment addresses. Implementation and physical acceptance remain gated on that validation.

## C6 recovery gate (2E)

Board: Waveshare ESP32-P4-WIFI6-DEV-KIT. Vendor [FAQ](https://docs.waveshare.com/ESP32-P4-WIFI6-DEV-KIT/FAQ) and [board documentation](https://www.waveshare.com/wiki/ESP32-P4-WIFI6-DEV-KIT). The reported coprocessor version 0.0.0 is not proof of the actual installed version. Current P4 runtime reports host 2.13.0; manifest pins package 2.13.1. Preserve the working image. Identify exact board revision, factory C6 image and flash layout, confirm vendor-supported programming access and recovery procedure, and verify a backup before selecting a matching ESP-Hosted slave build. Do not flash a generic C6 image or infer compatibility from package version alone. After a supported update validate SDIO transport and buffer metadata, AP and station, Wi-Fi rollback/recovery, VPN, Beast, MLAT, and USB continuity. No coprocessor update is performed by this commit.

## Diagnostic acceptance (2F)

Boot timing separates password KDF and AEAD self-test time; no security rounds changed. Late diagnostic wakeups now report elapsed FreeRTOS ticks, delay count and longest individual wall-clock sleep. Compare tick elapsed time with monotonic elapsed time before attributing a delay to task starvation or tick loss. Do not raise diagnostic task priority without evidence or change RF task affinity. Record USB/DSP/Beast drops and MLAT successes independently. Raw third-party logs still require local review before sharing.
