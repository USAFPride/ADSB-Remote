# Hardware validation and local build

Use an activated ESP-IDF 6.0.3 PowerShell environment on the development machine. Check branch and SHA first. Use a dedicated test receiver; don't interrupt production. CI builds all three profiles with clean configurations; existing local sdkconfig values may override defaults.

```powershell
git status --short
git log -1 --oneline
$Build = "build-validation-maint"
$Config = "sdkconfig.validation.maint"
$Defaults = "sdkconfig.defaults;tools/validation/sdkconfig.p4-v3.defaults;tools/validation/sdkconfig.vpn.defaults;tools/validation/sdkconfig.maintenance.defaults"
idf.py -B $Build -D "SDKCONFIG=$Config" -D "SDKCONFIG_DEFAULTS=$Defaults" -D IDF_TARGET=esp32p4 reconfigure
if ($LASTEXITCODE -ne 0) { throw "Reconfigure failed" }
idf.py -B $Build -D "SDKCONFIG=$Config" -D "SDKCONFIG_DEFAULTS=$Defaults" -D IDF_TARGET=esp32p4 build
if ($LASTEXITCODE -ne 0) { throw "Build failed" }
python tools/validation/check_build.py maintenance $Config $Build
if ($LASTEXITCODE -ne 0) { throw "Validation failed" }
```

After operator authorization only, substitute the verified serial port for COM5 if needed. Application-only flash is suitable only for a compatible existing bootloader and partition layout. Do not erase flash or change C6 firmware.

```powershell
idf.py -B $Build -D "SDKCONFIG=$Config" -p COM5 app-flash
if ($LASTEXITCODE -ne 0) { throw "Flash failed" }
$env:PYTHONIOENCODING = "utf-8"
$env:PYTHONUTF8 = "1"
idf.py -B $Build -D "SDKCONFIG=$Config" -p COM5 monitor
```

Serial monitor may reset the device; record startup SHA and keep private logs outside Git. Stop monitor with Ctrl+]. For automated tests follow [.github/workflows/remote-build.yml](../.github/workflows/remote-build.yml): Python unittest discovery and native CRC, demod, scanner, position, Beast and replay self-tests. Run all LAN/VPN/maintenance builds, not just local maintenance.

## Acceptance checklist
- Exact firmware SHA and passed CI; expected hardware, SDR and sample rate.
- Saved settings persist; protected AP and authenticated controls; public map limited to allowed fields.
- USB continuity and recovery, no normal-operation USB/DSP/local/Beast drops, no pressure-induced sustained lag.
- Stable internal/PSRAM memory and temperature; no unexplained restarts.
- Wi-Fi failure rollback and recovery, VPN recovery, Beast and MLAT feedback recovery; no plaintext fallback in VPN mode.
- Downstream PiAware synchronization and timestamp continuity; distinguish aircraft scarcity from timestamp faults. Recurring out-of-order timestamps after startup are investigated.
- 12–24 h uninterrupted soak, then heavier traffic validation; preserve exact logs privately.
- Factory reset only on spare or securely backed-up board with explicit approval.
- C6 warning retained until exact board-compatible firmware and recovery verified.

Use [production acceptance](PRODUCTION_ACCEPTANCE.md) for detailed existing gates. Record pass/fail/not tested per SHA, not per branch name. No physical test is implied by a successful compile.
