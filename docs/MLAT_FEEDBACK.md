# MLAT feedback and hardware security acceptance

Feedback is optional. The receiver polls the configured Beast host using a separate TCP socket, on the configured feedback port, every ten seconds. VPN builds require a leased WireGuard route for both sockets; no plaintext LAN fallback is permitted. The protocol is a 64-character random lowercase hexadecimal bearer token followed by a newline, and a single status line. Use only on a trusted LAN or VPN; it is not encrypted independently. No historical data is stored. The service checks PiAware timestamps and expiry and returns only status. Missing or failed feedback becomes unknown. Disabled timestamp output is displayed as disabled.

On the feeder host, copy tools/mlat_feedback.py from this repository. Generate a local token with openssl rand -hex 32. Store it in a protected environment file outside the repository. Run the script using python3 with --bind set to the local Beast listener address, --container set to the intended PiAware container name, and --port 30016. Restrict TCP access to the receiver/VPN peer using the host firewall. The service account requires permission to read the status via docker exec (Docker access is privileged); do not expose a Docker socket or unauthenticated management API. Use a dedicated status-file mount instead if deploying to an untrusted host. Configure the port and token in the Receiver tab. Blank port disables polling. Do not share token or local configuration.

Acceptance: verify synchronized on both tabs, disable feedback service and verify unknown, restore service and verify synchronized, interrupt VPN and verify no plaintext feedback route, restore VPN and check both sockets reconnect without RF drops. Verify stale PiAware status never reports synchronized. No changes to production feeder.

HTTPS is intentionally excluded. Current AES-GCM vault key remains in ordinary NVS; physical extraction protection is not implemented. Before hardware-backed NVS migration, confirm ESP32-P4 silicon-specific key scheme, back up full flash privately, validate on spare hardware, and document recovery and downgrade limits. Do not burn eFuses or change partitions during an app-only update.

C6 mismatch remains unresolved: verify vendor firmware and exact board revision, host protocol compatibility and recovery access before flashing. No coprocessor image is supplied or flashed by this change.

Third-party network INFO messages are suppressed at runtime where supported; warning/error output and explicit local console credentials still require private handling. Do not commit serial captures.


## Feedback troubleshooting

The feedback port is blank by default and must be entered explicitly; a placeholder is not a saved setting. A saved token is represented by asterisks, never its actual value. The feedback worker logs sanitized stage names and numeric socket errors, plus configured network attempts, valid replies (including unknown), failed network attempts, and age of the last valid reply (-1 before any reply). Disabled or missing configuration is reported by stage rather than counted as a network attempt. Check the serial output before changing firewall rules. No payloads, addresses or secrets are logged. These changes do not relax VPN binding or route leases.

The DietPi listener enables SO_REUSEADDR to permit immediate restart after completed TCP connections. This does not enable concurrent listeners or change authentication. Existing installations should update the script before restarting; sockets from an older version can still delay the first restart.
