# Production acceptance

The release uses a random per-device WPA2 setup AP credential. Obtain it locally by sending +APCODE over the physical UART. Do not include its output in support logs. Existing administration and upstream network credentials are preserved. Factory reset regenerates the setup credential. HTTP management remains trusted-network only; WireGuard protects the configured remote route. The reversible AES-GCM vault does not protect against physical flash extraction. Hardware-backed NVS key migration, secure boot and flash encryption require a separate board-specific backup and recovery validation; no eFuse programming is performed by this change.

## Hardware gates

- Verify configured device boots, upstream DHCP, dashboard login and Beast connection without re-entering saved settings.
- Verify setup AP rejects unauthenticated association, accepts the local UART credential, and permits authenticated provisioning. Verify invalid upstream credentials restore the previous network. Verify a fresh/reset unit can be claimed only through the protected AP; use a spare board or backed-up test device for reset.
- Disconnect and restore upstream Wi-Fi, then disable and restore the VPN peer. Check automatic reconnect, bounded queue handling, no stale replay, and local dashboard availability. Compare receiver and bridge counters; confirm PiAware MLAT synchronized using actual feeder status, not just a VPN handshake.
- Observe monotonic diagnostic intervals and report duration. A delayed task wakeup is not proof of RF loss; inspect USB, DSP and forwarding counters independently.
- Verify C6 firmware against the board vendor's exact revision and matching ESP-Hosted host protocol before any coprocessor update. Capture backup and rollback instructions first. Existing mismatch warning remains a release caveat until resolved. Do not flash a generic C6 image.
- Run overnight soak; inspect minimum and final heap, USB gaps, pressure, local and Beast drops, reconnects and timestamp continuity. Keep all deployment addresses, keys, credentials and receiver coordinates out of public artifacts.
