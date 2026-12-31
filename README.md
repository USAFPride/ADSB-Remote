# ADSB-Remote

**Maintenance phase.** Work focuses on stability, security and confirmed defects. See [priorities and community PR requirements](docs/DEVELOPMENT_ROADMAP.md) and the [operator acceptance procedure](docs/HARDWARE_VALIDATION.md).

A dedicated, low-power, ESP32-based ground receiver using a software-defined radio (SDR) for 1090 MHz Mode S and ADS-B reception, with Beast TCP forwarding, optional WireGuard transport, MLAT support and remote management without requiring a general-purpose computer at the antenna location.

Formerly **ADSBin**. Version 1.0.1 is the current release; [v1.0.0](docs/RELEASE_1_0_0.md) was the initial production release. Existing configuration keys, setup network names, protocol identifiers and the adsbin.bin and adsbin.elf filenames remain compatible. This project retains the original ADSBin and Novabox.Works attribution.

[Release notes](docs/RELEASE_1_0_0.md) · [Change history](CHANGELOG.md) · [Development roadmap](docs/DEVELOPMENT_ROADMAP.md)

A downstream feeder handles distribution and MLAT processing. Local management uses plaintext HTTP on a trusted network. Keep it off the public internet.

## Features

- Single RTL-SDR receiver operating at 1090 MHz.
- USB 2.0 High-Speed sample acquisition.
- Continuous 2.0 MS/s complex I/Q processing.
- Mode S and ADS-B demodulation and decoding.
- Aircraft identification, altitude, velocity and CPR positions.
- Sample-derived Beast timestamps with experimental MLAT support.
- Local aircraft tracking table and browser-based aircraft map.
- Beast TCP forwarding over Wi-Fi.
- Optional WireGuard VPN transport.
- Runtime Wi-Fi, Beast and receiver location configuration.
- Device authentication and protected credential storage.
- SDR acquisition, decode, network and temperature diagnostics.
- Automatic USB and network recovery mechanisms.
- Read-only serial status diagnostics.
- Offline host regression tests and automated firmware builds.

ADSB-Remote is intended for experimental ground-based aircraft
monitoring and feeder deployments. It is not a certified
aviation safety or navigation device.

## System architecture

```text
1090 MHz antenna
       |
    RTL-SDR
       |
  USB High-Speed
       |
+------v--------------------------------------+
| ESP32-P4                                    |
|                                             |
| USB acquisition -> IQ ring -> 1090 demod    |
|                                  |          |
|                           Mode S frames     |
|                                  |          |
|                             Decode task     |
|                              /       \      |
|                         Beast TCP   Traffic |
|                             |        table  |
|                             |          |    |
|                             |       Web UI  |
+-----------------------------|---------------+
                              |
                    Wi-Fi / WireGuard
                              |
                     Existing feeder
                              |
                Aircraft tracking networks
```

The ESP32-P4 performs sample acquisition and radio processing
locally. Beast forwarding and the local aircraft table are
separate consumers of the receive pipeline.

The downstream server can use compatible Beast-input software
such as readsb, PiAware or an existing feeder stack.

The receiver does not independently implement the proprietary
network submission protocols used by tracking services.

## Hardware

### Required equipment

| Component | Requirement |
|---|---|
| Processor | ESP32-P4, silicon revision 3.01 or newer |
| Development board | Waveshare ESP32-P4 Wi-Fi 6 development board or compatible hardware |
| Flash | 16 MB for the standard build |
| Memory | PSRAM supported by the board and configuration |
| Radio | One compatible RTL2832U-based RTL-SDR |
| Antenna | 1090 MHz ADS-B antenna |
| Network | Wi-Fi via the board's supported radio coprocessor |
| Power | Stable USB power supply with sufficient SDR current capacity |

The development board uses the ESP32-C6 Wi-Fi coprocessor through
ESP-Hosted. The ESP32-P4 itself performs the USB acquisition,
DSP and application processing.

### SDR compatibility

Development testing has included RTL2832U-based receivers from
RTL-SDR Blog, Nooelec and FlightAware.

Compatibility depends on the USB identity, tuner implementation
and driver support. Not every SDR model is guaranteed to work.

Only one SDR is adopted by the firmware. Connect it directly
to the High-Speed USB host port or through a compatible USB hub.

An additional SDR does not provide another receiving channel.

### Installation considerations

- Use an antenna designed for 1090 MHz.
- Place the antenna away from digital electronics and interference.
- Minimize RF cable loss.
- Use a stable power supply with adequate current headroom.
- Verify operating temperature in the intended enclosure.
- Keep the console/flashing interface separate from the USB host
  connection used by the SDR.

## Radio acquisition

The USB driver configures and controls the RTL2832U and supported
tuner hardware directly.

The configured sample stream consists of unsigned 8-bit
interleaved I/Q samples at 2.0 MS/s, approximately 4 MB/s of
raw sample data before USB protocol overhead.

The acquisition path uses High-Speed USB bulk transfers,
DMA-capable memory and PSRAM-backed buffering.

The firmware monitors USB streaming activity and implements
recovery mechanisms for interrupted or stalled acquisition.

See [USB acquisition validation](docs/USB_ACQUISITION_VALIDATION.md)
for acquisition testing and diagnostics.

## Build environment

The validated toolchain is:

- ESP-IDF 6.0.3.
- Target: `esp32p4`.
- Minimum silicon revision: 3.01.
- Standard flash size: 16 MB.
- Python 3 for build and host diagnostic utilities.

ESP-IDF Component Manager resolves the required managed
dependencies, including USB host support, ESP-Hosted,
remote Wi-Fi, cJSON and WireGuard.

The initial dependency resolution requires network access.

### Version 1.0.1 installation and recovery

Use the [v1.0.1 release notes](docs/RELEASE_1_0_1.md) and [validated profile builds and recovery gates](docs/HARDWARE_VALIDATION.md). Releases provide source and documentation; users build their chosen profile with ESP-IDF 6.0.3. Keep build outputs separate from hardware acceptance records. A checkout of main is not a verified installation or rollback image. No device operation is authorized by these instructions. Verify the selected slot, complete rollback copy, bootloader and partition layout before considering any application replacement. A physical factory reset destroys credentials.

The December 28 hardware-accepted Maintenance application is recorded separately from binaries built by users from the v1.0.1 source.

### Standard build

Open an ESP-IDF 6.0.3 terminal in the repository root. Select the desired LAN, VPN or Maintenance profile using the validated build procedure in [WireGuard validation](docs/WIREGUARD_VALIDATION.md).

```shell
idf.py --version
idf.py set-target esp32p4
idf.py build
```

Run `set-target` only when initializing a new build environment
or intentionally regenerating the target configuration.

The standard application image is generated at:

```text
build/adsbin.bin
```

The project uses two 3 MiB OTA application partitions.

### Windows development utilities

| Utility | Purpose |
|---|---|
| `tools/validation/build_hardening.ps1` | Build and check one profile in a fresh directory |
| `tools/monitor.bat` | Open serial console |
| `tools/qc.bat` | Open read-only serial status monitor |

### Build profiles

The validation profiles are maintained in `tools/validation/`.

| Profile | Purpose |
|---|---|
| LAN | Trusted private-network Beast forwarding |
| VPN | Beast forwarding through WireGuard |
| Maintenance | VPN forwarding plus permitted VPN web management |

The common ESP32-P4 production-silicon profile enables the
web configuration interface and experimental MLAT capability.

VPN and maintenance builds include additional networking
configuration, including increased socket capacity.

An ordinary `idf.py build` on a fresh checkout uses the December 20 Maintenance configuration, including MLAT timestamps, VPN web management and 24 lwIP sockets. See [standard builds and migration](docs/WIREGUARD_VALIDATION.md#standard-maintenance-build).

Clean builds compile WireGuard support by default. This is a
build capability only: the tunnel remains off until explicitly
enabled in saved settings and valid peer and destination
configuration is present. CI's LAN-only profile explicitly
disables WireGuard for diagnostic coverage; VPN and maintenance
profiles enable it.

The GitHub Actions workflow builds all three profiles and
runs the offline Python regression suite.

The optional activity LED controls and web firmware panel have been removed. The existing application slots remain in place for compatibility. Updates require separately approved local serial maintenance. The [DietPi example](docs/REMOTE_RECEIVER.md#dietpi-feeder-example) shows where to connect a downstream Beast listener.

## Configuration

Deployment-specific configuration belongs on the receiver,
not in the source tree or compiled firmware defaults.

Use the receiver's local setup and management interface to
configure the device.

The intended setup sequence is:

1. Power the ESP32-P4 and connect the SDR.
2. Access the local receiver setup interface.
3. Complete device authentication setup.
4. Configure and test the Wi-Fi connection.
5. Configure the downstream Beast destination.
6. Enter the receiver antenna latitude, longitude and elevation.
7. Configure WireGuard when using a VPN-enabled build.
8. Enable the required forwarding and MLAT preferences.
9. Verify receiver and feeder operation.

The receiver stores runtime preferences in persistent
device storage. Sensitive credential handling is provided
by the device security component.

New installations and factory resets use the WPA2 setup AP password
`ADSBin!!`. Create an independent administrator password, then change the AP
password promptly through **System → Security**. Setup remains available if
you defer the change. The authenticated dashboard warns while the default is
active. Firmware upgrades retain existing AP passwords, including legacy
generated credentials.

The authenticated **System → Security** page can set or
generate a WPA2 password for the setup access point. The
saved passwords are stored in the encrypted credential vault and
restored at boot. Applying a replacement disconnects clients
currently using the setup AP; station Wi-Fi and receiver
services continue running. See the
[setup AP security acceptance record](docs/SETUP_AP_SECURITY.md).

Do not put actual deployment addresses, Wi-Fi passwords,
VPN credentials, private keys or receiver exports into
repository files.

See [remote receiver documentation](docs/REMOTE_RECEIVER.md)
and the WireGuard documentation for additional details.

## Beast TCP forwarding

ADSB-Remote acts as a Beast TCP client and connects to the
configured downstream receiver or feeder service.

The Beast stream supports:

- Type 2 messages carrying 56-bit Mode S frames.
- Type 3 messages carrying 112-bit Mode S frames.
- Beast byte escaping.
- Sample-derived 12 MHz timestamps when enabled and valid.

Uncalibrated signal strength is not represented as a
fabricated RSSI measurement.

Forwarding requires an authorized and configured transport.

The private-LAN build restricts destination addresses.
VPN builds apply WireGuard connection and routing policies.

When connectivity is interrupted, the receiver implements
reconnection and stale-frame discard behavior.

The downstream feeder must be configured to receive the
connection. Its listening port and network configuration
depend on the particular feeder installation.

## WireGuard

WireGuard support is optional at build time.

It allows an ADSB-Remote receiver at a remote location to send
Beast data to an existing server over an encrypted tunnel.

Management access over the tunnel is separately controlled.

The VPN implementation uses restricted routes rather than
an unrestricted default-route tunnel.

See:

- [WireGuard activation](docs/WIREGUARD_ACTIVATION.md)
- [WireGuard validation](docs/WIREGUARD_VALIDATION.md)
- [WireGuard porting notes](docs/WIREGUARD_PORTING.md)

Do not expose the receiver's management interface directly
to the public internet.

## MLAT

Multilateration requires consistent relative arrival-time
measurements across participating receivers.

ADSB-Remote derives Beast timestamps from the SDR sample stream
rather than network arrival times.

Timestamp integrity depends on uninterrupted acquisition,
sample-clock behavior and correct treatment of discontinuities.

The antenna reference location is configured manually.
Global CPR decoding does not require a receiver reference;
local CPR and receiver-relative geometry use one when available.

### Remote receiver location and MLAT

Latitude, longitude and elevation configured in ADSB-Remote are not automatically propagated to downstream feeding services through Beast TCP. Configure the physical antenna location independently in each applicable feeder or service account, not the location of the feeder server or VPN endpoint. Update these settings when relocating the receiver, using each service's required elevation units and reference.

If using MLAT, additional Ultrafeeder configuration and potentially additional containers are required, especially when an existing receiver is at a different location. See [remote receiver location and MLAT deployment](docs/REMOTE_RECEIVER.md#receiver-location-and-mlat).

MLAT support remains experimental. A successful firmware
build or a connected Beast stream is not sufficient evidence
of MLAT qualification.

See:

- [MLAT experimental implementation](docs/MLAT_EXPERIMENTAL.md)
- [MLAT runtime control](docs/MLAT_RUNTIME_CONTROL.md)
- [MLAT timestamp integrity](docs/MLAT_TIMESTAMP_INTEGRITY.md)
- [Adaptive clock experiment](docs/MLAT_ADAPTIVE_CLOCK_EXPERIMENT.md)

## Web dashboard

The receiver provides browser-based monitoring and
configuration in supported build profiles.

Available functionality includes:

- Receiver and SDR health.
- Aircraft tracking and map display.
- USB acquisition and decode diagnostics.
- Beast forwarding statistics.
- Wi-Fi provisioning and connection testing.
- Receiver antenna location.
- MLAT configuration.
- WireGuard configuration in supported builds.
- Device authentication and system management.

The web dashboard is the primary graphical interface.

See [live aircraft map documentation](docs/LIVE_AIRCRAFT_MAP.md).

## Serial diagnostics

Use **System ? Serial diagnostics** after login. Choose **Normal** for minute health totals, **Detailed** for ten-second receiver and forwarding counters, or **Debug** for profiling. Select **Apply until reboot**. Use **Refresh diagnostics** to check the active mode. Reboot restores Normal. Keep serial output private, especially the physical setup credential. See the [acceptance checklist](docs/PRODUCTION_ACCEPTANCE.md#pr-31-hardware-checklist).

The serial console provides firmware logs and a read-only
receiver status command:

```text
+STATUS
```

The status response includes SDR presence and streaming
state, temperature, receiver health and decode counters.

Install the host serial dependency:

```shell
python -m pip install -r tools/bench/requirements.txt
```

List available serial interfaces:

```shell
python tools/bench/adsbin_bench.py list-ports
```

Read one status snapshot:

```shell
python tools/bench/adsbin_bench.py status --port COM7
```

Monitor continuously:

```shell
python tools/bench/adsbin_bench.py monitor --port COM7
```

Replace COM7 with the receiver's actual console port.

See the [serial diagnostic contract](tools/bench/WIRE_CONTRACT.md).

## Offline regression tests

Run the host test suite from the repository root:

```shell
python -m unittest discover -s tools/bench/tests -p "test_*.py" -v
```

The suite covers Mode S CRC, CPR position calculations,
serial buffering, status parsing and diagnostic command
dispatch.

The offline tests do not transmit synthetic aircraft
messages to the receiver or to tracking networks.

See [host test documentation](tools/bench/tests/README.md).

## Repository layout

```text
ADSB-Remote/
  main/
  components/
    common/
    config/
    demod1090/
    device_security/
    modes_decode/
    receiver_ref/
    remote_beast/
    status/
    traffic/
    usb_rtlsdr/
    web_ui/
    wifi_link/
  docs/
  licenses/
  tools/
    bench/
    validation/
  .github/workflows/
  sdkconfig.defaults
  partitions.csv
```

| Component | Responsibility |
|---|---|
| common | Shared types and errors |
| config | Persistent receiver settings |
| demod1090 | 1090 MHz signal demodulation |
| device_security | Authentication and protected secrets |
| modes_decode | Mode S validation and ADS-B decoding |
| receiver_ref | Configured antenna reference position |
| remote_beast | Beast forwarding and VPN integration |
| status | Health, temperature and status reporting |
| traffic | Aircraft tracking and aging |
| usb_rtlsdr | USB SDR configuration and acquisition |
| web_ui | Dashboard and management endpoints |
| wifi_link | Network initialization and provisioning |

## Validation status

The operator reported 23 hours of RC2 operation without reboot, with all expected services operational. The monitoring record is incomplete. This establishes neither a measured 24-hour interval nor hardware acceptance of the newly branded images. See the [evidence record](docs/PRODUCTION_ACCEPTANCE.md#release-evidence-for-v100).

Keep the factory ESP32-C6 firmware. The startup version warning remains an accepted unresolved limitation. The v1.0.1 release covers ESP32-P4 LAN, VPN and Maintenance profiles.

## License and attribution

ADSB-Remote is distributed under the
[PolyForm Noncommercial License 1.0.0](LICENSE.md).

Commercial use requires separate licensing from the
applicable rights holder.

The project retains attribution for the BSD-licensed
antirez dump1090 lineage and other applicable dependencies.
See [THIRD_PARTY.md](THIRD_PARTY.md) and the
[upstream license texts](licenses/).

## Disclaimer

ADSB-Remote is an experimental, receive-only aircraft monitoring
system. Reception and decoding may be incomplete, inaccurate
or interrupted.

It is not certified for navigation, separation, collision
avoidance or other safety-critical functions.

See [DISCLAIMER.md](DISCLAIMER.md).

## Development handoff

See [AGENTS.md](AGENTS.md) for coding-agent instructions and [architecture](docs/ARCHITECTURE.md), [roadmap](docs/DEVELOPMENT_ROADMAP.md), [baseline](docs/PERFORMANCE_BASELINE.md), [benchmark protocol](docs/BENCHMARK_RESULTS.md), [security policy](docs/SECURITY_POLICY.md), and [hardware validation](docs/HARDWARE_VALIDATION.md) for the coordinated development workflow.
