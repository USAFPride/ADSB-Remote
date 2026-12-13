# Architecture

ADSBin is a standalone ground-based 1090 MHz Mode S / ADS-B receiver, not an airborne GDL90/ForeFlight system. Target: Waveshare ESP32-P4-WIFI6-DEV-KIT, P4 rev 3.2 observed, 400 MHz, 16 MB flash and 32 MB PSRAM; onboard ESP32-C6 Wi-Fi via SDIO. Toolchain ESP-IDF 6.0.3, minimum P4 rev 3.01.

```text
Antenna -> RTL-SDR -> USB bulk IQ -> bounded IQ ring -> demodulation (core 0)
    -> Mode S frame queue -> decode / traffic (core 1)
    -> Beast TCP sender -> trusted LAN or restricted WireGuard -> existing feeder
    -> local tracking / authenticated management / public read-only map
Downstream MLAT status -> authenticated-token feedback worker -> status display
```

| Area | Source |
|---|---|
| USB acquisition, recovery | components/usb_rtlsdr |
| Preamble, PPM, candidate recovery | components/demod1090 |
| Mode S decoding / CPR | components/modes_decode |
| Pipeline orchestration | main/adsbin_app.c |
| Beast and VPN | components/remote_beast |
| Wi-Fi setup | components/wifi_link |
| Persistent settings | components/config |
| Credential vault | components/device_security |
| Local dashboard | components/web_ui |
| Host and native regression | tools/bench |
| Build validation | tools/validation |

Current stream: unsigned interleaved 8-bit IQ, 2 MS/s (4 MB/s), 16,384 pairs per block, nominal block duration 8.192 ms. USB and DSP must never wait for the network. Preserve original physical sample origin when recovering timing hypotheses; invalidate timestamps on known acquisition discontinuities according to existing policy. Downstream feeder performs submission and MLAT processing; ADSBin does not independently compute network MLAT positions.

Build profiles: LAN, VPN, maintenance. VPN never falls back to unencrypted LAN forwarding. Public map uses narrowly allowlisted read-only endpoints; private management remains authenticated.

See [deployment](REMOTE_RECEIVER.md), [USB validation](USB_ACQUISITION_VALIDATION.md), [MLAT timing](MLAT_TIMESTAMP_INTEGRITY.md), [feedback](MLAT_FEEDBACK.md), [map](LIVE_AIRCRAFT_MAP.md) and [security](SECURITY_POLICY.md).
