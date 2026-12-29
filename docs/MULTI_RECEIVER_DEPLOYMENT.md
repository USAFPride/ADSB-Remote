# Multi-receiver production deployment

Each physical receiver has an independent sample clock. Keep its Beast stream isolated from other receivers when feeding a timestamp-sensitive MLAT client. For independent FlightAware sites, use a dedicated PiAware instance, persistent unique feeder identity and accurate antenna location for each receiver. A dedicated bridge is recommended for the relay architecture below, but is not required if an equivalent isolated Beast transport is available.

## Example relay deployment

| Component | Receiver 01 example |
| --- | --- |
| Bridge container | `adsb-remote-01-bridge` |
| PiAware container | `adsb-remote-01-piaware` |
| Host Beast input | TCP 30014 |
| Internal Beast relay | TCP 30015 |
| Optional authenticated feedback | TCP 30016 |
| Restart policy | `unless-stopped` |

Use separate Compose projects or distinct service aliases and networks for additional receivers. Allocate non-conflicting published host ports; internal ports may be reused on isolated networks. In this example PiAware uses relay mode with `BEASTHOST=beast-bridge` and `BEASTPORT=30015`. Keep the service alias stable when renaming containers. Configure the optional feedback service to query the corresponding PiAware container; protect its token and restrict listener access. See [MLAT feedback](MLAT_FEEDBACK.md) and [remote receiver](REMOTE_RECEIVER.md).

## Production maintenance

- Keep both bridge and feeder in the production inventory, backup plan and update review. Do not stop them as test cleanup.
- Preserve Compose files, bridge code, persistent feeder identity/configuration and protected feedback configuration. Verify actual backup coverage and recovery procedures.
- When renaming existing containers, update Compose container names and any feedback service references first; preserve network aliases, ports, volumes and feeder identity. Reload systemd after changing its unit. Avoid unnecessary recreation or changes to unrelated feeders.
- Verify the bridge receives the remote connection, PiAware receives Beast data and sends messages to FlightAware, and feedback service is active if enabled. Check MLAT synchronization separately; a connected MLAT client alone does not prove synchronization.
- Do not merge independent sample clocks into a single MLAT input or create forwarding loops.

## Acceptance example (2026-12-29)

Receiver 01 bridge and PiAware were renamed from legacy test names without recreating containers. Both started successfully with persistent restart policies; PiAware 11.1 authenticated and delivered aircraft messages, and the feedback service was active. The MLAT client detected 12 MHz Beast input and connected; subsequent synchronization was accepted as an assumption, not independently measured. No firmware changes were needed.
