# Production acceptance

The release uses a random per-device WPA2 setup AP credential. Obtain it locally by sending +APCODE over the physical UART. Do not include its output in support logs. Existing administration and upstream network credentials are preserved. Factory reset regenerates the setup credential. HTTP management remains trusted-network only; WireGuard protects the configured remote route. The reversible AES-GCM vault does not protect against physical flash extraction. Hardware-backed encryption and secure boot are deferred under the accepted threat model; no eFuse programming is performed.

## Hardware gates

- Verify configured device boots, upstream DHCP, dashboard login and Beast connection without re-entering saved settings.
- Verify setup AP rejects unauthenticated association, accepts the local UART credential, and permits authenticated provisioning. Verify invalid upstream credentials restore the previous network. Verify a fresh/reset unit can be claimed only through the protected AP; use a spare board or backed-up test device for reset.
- Disconnect and restore upstream Wi-Fi, then disable and restore the VPN peer. Check automatic reconnect, bounded queue handling, no stale replay, and local dashboard availability. Compare receiver and bridge counters; confirm PiAware MLAT synchronized using actual feeder status, not just a VPN handshake.
- Observe monotonic diagnostic intervals and report duration. A delayed task wakeup is not proof of RF loss; inspect USB, DSP and forwarding counters independently.
- Verify C6 firmware against the board vendor's exact revision and matching ESP-Hosted host protocol before any coprocessor update. Capture backup and rollback instructions first. Existing mismatch warning remains a release caveat until resolved. Do not flash a generic C6 image.
- Run overnight soak; inspect minimum and final heap, USB gaps, pressure, local and Beast drops, reconnects and timestamp continuity. Keep all deployment addresses, keys, credentials and receiver coordinates out of public artifacts.

## Accepted credential-storage threat model (2D)

Hardware-backed NVS encryption, full flash encryption, secure boot and permanent debug restrictions are optional future enhancements, not release gates for this deployment. Retain AES-256-GCM secret storage and PBKDF2-HMAC-SHA256 administrator password hashing at 200,000 rounds. No eFuse writes, partition changes or HTTPS. The encryption key resides in ordinary NVS; physical flash extraction or unauthorized firmware can recover secrets. Local HTTP can expose credentials to an observer on the management path. Use trusted management networks, unique per-device VPN credentials, restricted destination/port firewall policies and an isolated Wi-Fi network. Revoke the peer and rotate affected credentials if a device is lost. Protect backups and physical UART access. Do not claim resistance to physical extraction.

NVS initialization errors must preserve the existing partition rather than silently erase credentials. Deliberate physical factory reset remains supported. A fresh claim/reset test on a spare or securely backed-up device remains an acceptance gate.

## C6 recovery gate (2E)

Board: Waveshare ESP32-P4-WIFI6-DEV-KIT. Vendor [FAQ](https://docs.waveshare.com/ESP32-P4-WIFI6-DEV-KIT/FAQ) and [board documentation](https://www.waveshare.com/wiki/ESP32-P4-WIFI6-DEV-KIT). The reported coprocessor version 0.0.0 is not proof of the actual installed version. Current P4 runtime reports host 2.13.0; manifest pins package 2.13.1. Preserve the working image. Identify exact board revision, factory C6 image and flash layout, confirm vendor-supported programming access and recovery procedure, and verify a backup before selecting a matching ESP-Hosted slave build. Do not flash a generic C6 image or infer compatibility from package version alone. After a supported update validate SDIO transport and buffer metadata, AP and station, Wi-Fi rollback/recovery, VPN, Beast, MLAT, and USB continuity. No coprocessor update is performed by this commit.

## Diagnostic acceptance (2F)

Boot timing separates password KDF and AEAD self-test time; no security rounds changed. Late diagnostic wakeups now report elapsed FreeRTOS ticks, delay count and longest individual wall-clock sleep. Compare tick elapsed time with monotonic elapsed time before attributing a delay to task starvation or tick loss. Do not raise diagnostic task priority without evidence or change RF task affinity. Record USB/DSP/Beast drops and MLAT successes independently. Raw third-party logs still require local review before sharing.

## Consolidated acceptance (2G)

Baseline d7bace2: operator confirmed clean web interface, Beast and MLAT recovery, synchronized feedback; serial capture showed 11/11 successful polls, no reported USB/DSP/Beast drops, and one delayed diagnostic wakeup. All three build profiles and offline tests passed for that baseline. These results do not validate subsequent firmware. Record the exact flashed commit and CI result, verify existing credentials and UI, repeat interrupted Wi-Fi/VPN/feedback and reboot checks, then run 12–24 hours uninterrupted. Compare RF sample rate, drop counters, memory floor, MLAT synchronization and recurring out-of-order timestamps. Factory reset on a spare or recoverable device and C6 recovery remain unverified. Do not claim full hardware acceptance until these checks are documented; C6 mismatch remains a known caveat, not evidence of a failed RF pipeline.
