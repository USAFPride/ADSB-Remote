# Security policy and development constraints

Accepted threat model: controlled physical placement, trusted local management, restricted remote connectivity. Physical flash extraction or unauthorized firmware may reveal credentials. Local HTTP itself is plaintext. Do not describe this device as physically tamper-resistant or as providing encrypted HTTP.

Retain AES-256-GCM reversible secret vault with ordinary NVS key, salted PBKDF2-HMAC-SHA256 administrator password hashing (200,000 rounds), protected per-device setup AP, authenticated private management, masked credentials, bounded public map status, restricted WireGuard routes and explicit physical factory reset. Hardware-backed NVS, secure boot, full flash encryption and permanent debug restrictions are deferred. HTTPS is excluded. Do not erase NVS on initialization errors or change partitions/eFuses without explicit approval.

Use unique revocable VPN peers and restricted destination/port policies; isolate receiver Wi-Fi and use trusted management paths. Revoke peer and rotate affected credentials if lost. Setup code retrieval is local UART only; never share its output. No secrets, private IPs, DDNS, receiver coordinates, serial identifiers, raw RF captures or unreviewed logs in Git, CI artifacts, issues or PRs. Keep backups private. Public map intentionally exposes aircraft positions, configured map origin and minimal health; it must never expose private status JSON or configuration. Browser map tiles disclose the viewed region to providers.

## Local coding agent
Use least-privilege workspace access and approvals for external actions. Keep credentials and private files outside the workspace. No production DietPi/UDM administrative access or unattended hardware flashing. Use a test receiver, and require explicit approval for destructive/reset operations, production changes or C6 firmware updates.

See [production acceptance](PRODUCTION_ACCEPTANCE.md) for recovery gates and [third-party ledger](../THIRD_PARTY.md) for source provenance. Review existing Git history and CI artifacts before release; this document is not an assertion that a complete privacy audit has passed.
