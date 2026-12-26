# Setup access point security

The **System → Security** page lets an authenticated administrator generate or
manually set the setup access point password. Passwords must contain 8–63
printable ASCII characters. The page provides show/hide and copy controls and
warns that connected AP clients will disconnect when a replacement is applied.

The password is held in the existing encrypted credential vault and restored
when the setup AP starts. Existing AP settings remain in effect until an
administrator explicitly saves a replacement. The password can be retrieved
only by an authenticated management session; responses use no-store caching.
Mutating requests retain the existing same-origin and session protections.
Passwords are not written to routine logs.

Applying a replacement updates only the AP interface configuration. It does
not stop Wi-Fi or change station credentials, WireGuard, Beast forwarding, or
MLAT state. AP clients must reconnect using the replacement password.

## Hardware acceptance record

**Result: 7/7 hardware acceptance tests passed**, reported by the operator on
2026-12-26. Reported coverage includes password replacement, iPhone connectivity,
uninterrupted receiver services, persistence across reboot, and rejection of
the previous password. No credentials or device-specific secrets are recorded
here.

These results apply to the tested hardware and firmware configuration. Repeat
the acceptance checks after changes to AP handling, credential storage, or the
hosted Wi-Fi stack.
