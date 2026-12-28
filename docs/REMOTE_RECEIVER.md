# Standalone ADS-B receiver deployment

For installation or replacement, identify the exact profile, board and approved artifacts first. Follow the [hardware and rollback gates](HARDWARE_VALIDATION.md). Keep existing installations unchanged while identity or recovery remains uncertain. Preserve credentials and use a trusted management network.

ADSB-Remote is a ground-based 1090 MHz Mode S / ADS-B receiver
running on the ESP32-P4.

The receiver performs USB SDR acquisition, signal demodulation,
message decoding and local aircraft tracking. Received frames
are forwarded using Beast TCP to an existing feeder service.

## Deployment architecture

```text
1090 MHz antenna
    |
RTL-SDR
    |
ESP32-P4 running ADSB-Remote
    |
Wi-Fi
    |
Trusted LAN or WireGuard tunnel
    |
Existing Beast-compatible feeder server
    |
Aircraft tracking services
```

A general-purpose computer is not required at the SDR location.
The downstream feeder server remains responsible for tracking
network submission and any applicable MLAT client processing.

## Build profiles

| Profile | Intended use |
|---|---|
| LAN | Trusted private-network forwarding |
| VPN | Remote forwarding over WireGuard |
| Maintenance | VPN forwarding with permitted remote web management |

The standard validation environment uses ESP-IDF 6.0.3
and ESP32-P4 silicon revision 3.01 or newer.

## Receiver configuration

Configure deployment-specific settings through the receiver's
supported local management interface:

1. Complete device authentication setup.
2. Provision Wi-Fi credentials.
3. Configure the downstream Beast destination.
4. Configure the receiver antenna coordinates and elevation.
5. Configure WireGuard when required by the build and deployment.
6. Set the forwarding and experimental MLAT preferences.
7. Verify receiver health and downstream message reception.

Do not compile deployment credentials or endpoint addresses
into firmware defaults.

## Transport security

Beast TCP does not inherently provide encrypted transport.

Use a trusted private network or a configured WireGuard tunnel.
Do not expose the receiver management interface directly to
the public internet.

VPN forwarding and VPN-based web management are separately
controlled. Preserve the restricted-route and transport
authorization policies.

### Management and credential precautions

Management uses local HTTP, not HTTPS. Use only a trusted private network or the WPA2 setup AP; never expose management directly to the internet. New installations and factory resets use the published AP password `ADSBin!!`; change it promptly in authenticated System > Security. Firmware upgrades retain existing AP passwords. HTTP itself does not encrypt credentials. The AES-GCM development vault prevents accidental plaintext disclosure but stores its encryption key in ordinary NVS and does not protect against physical flash extraction. Hardware-backed protection is optional and deferred for this deployment. Use unique, revocable device credentials, isolate the receiver network, restrict VPN access to required feeder services, and rotate credentials if the device is lost. Do not claim physical extraction resistance. Saved secrets are not returned by the configuration interface. The physical UART can retrieve an unsaved legacy generated AP credential as described in [Production acceptance](PRODUCTION_ACCEPTANCE.md); keep that output out of support logs. User-configured AP passwords are shown only in authenticated System > Security.

WireGuard configuration changes apply after reboot. VPN-capable builds fail closed: they never fall back to plaintext LAN Beast forwarding, including when VPN is disabled. Disabling VPN can interrupt remote management. LAN builds are intended only for trusted private networks.

## Operational verification

Confirm:

- SDR presence and continuous sample streaming.
- Valid Mode S and ADS-B message reception.
- Beast connection and increasing transmitted-frame counters.
- Downstream feeder message reception.
- USB recovery after disconnect and reconnect.
- Wi-Fi and VPN recovery after connectivity interruptions.
- Persistence of runtime settings across normal reboots.
- Acceptable temperature and resource utilization.
- Timestamp integrity when experimental MLAT is enabled.

A working Beast connection does not establish MLAT qualification.

## Related documentation

- [Project overview](../README.md)
- [WireGuard validation](WIREGUARD_VALIDATION.md)
- [WireGuard development history](WIREGUARD_ACTIVATION.md)
- [USB acquisition validation](USB_ACQUISITION_VALIDATION.md)
- [MLAT timestamp integrity](MLAT_TIMESTAMP_INTEGRITY.md)
- [MLAT runtime control](MLAT_RUNTIME_CONTROL.md)
- [Live aircraft map](LIVE_AIRCRAFT_MAP.md)
- [Serial diagnostics](../tools/bench/WIRE_CONTRACT.md)

## DietPi feeder example

A DietPi host runs Docker with readsb in Ultrafeeder and a separate PiAware container. ADSB-Remote initiates a TCP connection to the Beast **input** listener. The example uses documentation address `192.0.2.20` and an illustrative port mapping. Substitute an allowed private LAN endpoint or the configured WireGuard destination. The example address is intentionally unsuitable for deployment.

```text
P4 Beast client -> 192.0.2.20:30004 -> Ultrafeeder/readsb Beast input
                                       readsb Beast output -> PiAware
P4 feedback client -> 192.0.2.20:30016 -> optional PiAware status reader
```

Choose separate input and output listeners. For example, PiAware can consume the readsb Beast output at `ultrafeeder:30005` on a private Docker network when configured that way. Match actual container names and port mappings. Feed this receiver once and avoid loops or mixing unrelated sample clocks. Treat the feeder account, location and service credentials as private. The receiver does not need Docker access.

Confirm incoming frames and aircraft in readsb first, then PiAware ingestion and service status. Check [feedback freshness](MLAT_FEEDBACK.md) separately. A working TCP feed alone cannot establish synchronization. A VPN interruption must never redirect either socket over plaintext LAN.
