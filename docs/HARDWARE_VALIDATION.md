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

## Consolidated verification

Run Python discovery, native suites and synthetic replay in the workflow order, including `node tools/bench/native/test_rf_window.js`. Windows host tests use MSYS2 UCRT64 GCC on PATH. Use separate output directories and SDK configurations for LAN, VPN and maintenance. Run `tools/validation/check_build.py` for each to check configuration, image size, application archive inventory and applicable route hooks. Use the [hardware checklist](PRODUCTION_ACCEPTANCE.md#pr-31-hardware-checklist) after software validation. Detailed or Debug is needed for ten-second counters.

## PR 31 public map and diagnostic timing retest

Run `node tools/bench/native/test_public_map.js` with the offline regressions. This executes the status functions against synthetic responses. The native Beast test checks feedback expiry and reconnects. Neither exercises physical reception or browser layout.

1. On desktop and a narrow phone viewport, open the public map without logging in. Check the five original icons in Wi-Fi, VPN, RF, Beast and MLAT order below the controls and NEXRAD attribution. Uptime follows the icons. Check radar and ring toggles, pan, zoom, aircraft selection and attribution. Verify login returns the status panel to the dashboard and logout restores the public placement.
2. Leave the public page open across an authorized P4 restart. Record uptime before restart and after the first successful status poll. It must restart near zero and advance again at the next minute. On failure or a stalled status request expect unknown indicators and a dash for uptime. Delay aircraft or origin responses independently and confirm status still polls every three seconds while visible. Check returning from a hidden tab cannot show old sync before a fresh poll.
3. With authorized test feedback, check actual downstream synchronization. Interrupt feedback while keeping Beast connected. Expect Sync unknown after the next failed feedback poll or the existing 30-second freshness bound, plus the next visible status refresh. Reconnect Beast within 30 seconds and verify previous sync cannot return until feedback from the new connection succeeds. Confirm disabled, disconnected, synchronizing and synchronized states separately. Check private routes still require login.
4. Compare equal observation windows with no management traffic, public polling only, authenticated dashboard polling and isolated authorized logins. Keep logging mode, RF load and network conditions comparable. Note login start/end and page actions using relative times only. Keep credentials, HTTP bodies, session data and raw captures out of the record. Include an idle interval between trials.
5. Compare monotonic sleep time, tick elapsed time, maximum individual sleep, sleep count, snapshot durations and report duration with action times. A long sleep with advancing ticks supports delayed resumption. Divergent tick and wall time needs separate investigation. Assess snapshot or logging delays separately. Compare RF and forwarding counters before and after each event and repeat the normal soak.

## Login isolation acceptance

Use the [50-hour reference](PERFORMANCE_BASELINE.md) and [counter definitions](ARCHITECTURE.md#timing-and-counter-interpretation). Keep the earlier application and ELF for comparison. Record candidate binary and ELF SHA-256, branch base, local changes, IDF, profile and reset reason. Do not assume the version string distinguishes uncommitted builds.

1. After authorized application-only installation, verify the booted ELF prefix, retained settings, both startup self-tests, AP, station, tunnel, Beast and independent downstream MLAT status. Keep a private serial log and never request setup credentials during logging.
2. During active reception use Debug as in the baseline. Warm up once to allocate the worker. Record worker stack headroom and the one-time heap step, then collect at least five minutes each of idle management, public polling and authenticated read-only polling. Keep a separate observer browser polling during all login trials.
3. Perform ten spaced authorized administrator logins, logging out between attempts and allowing at least two complete diagnostic windows between starts. Include higher traffic. Record only relative action times, HTTP result codes and durations. Verify other clients still get fresh public uptime and authenticated reads during derivation. Check one overlapping attempt is refused without a second KDF. Test a wrong valid-length password and immediate retry (401 then 429), then a successful login after cooldown. Verify logout invalidates the session. Use a recoverable test unit for password-change and reset cases.
4. Match each accepted/start/end time to the surrounding `pipeline_timing`, `diag_timing`, RF, Beast and feedback reports. Inspect at least the preceding, overlapping and following windows. Compare depth, QDROP, decode age, sender age/gap, backpressure, tick time, snapshot time and pressures. High decode and Beast age together implicate upstream delay. High Beast-only age with backpressure favors the forwarding path. Check for incomplete dispatch/release, growth across repeated attempts or an unresponsive login slot.
5. Repeat a continuous Debug soak for at least 50 h 16 min under comparable load. Take aligned start/end cumulative counters after warm-up, include queue depth and inflight at boundaries, and log occasional controlled logins without intentional outages. Preserve minimum and final internal heap, largest block, PSRAM, temperature, resets, HTTP failures, SDIO events and downstream synchronization. Run separate recovery tests, then restore Normal.
6. Require zero new frame, USB, DSP, traffic or forwarding loss in normal reception, no unexplained long scheduling gaps, stable resources, responsive management, no auth bypass and no unplanned reconnects. Investigate every exception before acceptance. If delays persist, capture sanitized relative event times and correlate scheduler running/blocked periods, tick progress, lock waits and network pressure on a test receiver before any scheduler redesign.

## PR 31 final local validation

December 17, 2026, Windows PowerShell. See [tested artifact and disposition](PRODUCTION_ACCEPTANCE.md#pr-31-extended-reliability-acceptance). Local HEAD and the cached upstream both resolved to `ba05628a7bc02795271f726ee36998fec557d6fd`. No remote query or CI run. All three rebuilds used the dirty working tree. For reproducibility, this Python command fingerprints current project firmware inputs with normalized line endings. It excludes SDK and managed sources, generated files, tests and Markdown. The result `2d3bac9168310a23cd0c4a01ee298d7baec7a1931eeebf190fbf30ea007fe20a` was calculated at review time, not during the soak.

```python
from pathlib import Path
import hashlib,subprocess
paths=subprocess.check_output(['git','ls-files','--cached','--others','--exclude-standard','--','components','main','CMakeLists.txt','partitions.csv','sdkconfig.defaults','tools/validation/*.defaults']).decode().splitlines()
h=hashlib.sha256()
for name in sorted(set(paths)):
 if not name.endswith('.md'):
  h.update(name.encode()+b'\0'+hashlib.sha256(Path(name).read_bytes().replace(b'\r\n',b'\n')).digest())
print(h.hexdigest())
```

### Regression commands and results

Run in a disposable process. Each command exited 0. Elapsed seconds include command startup. No regression warnings or failures. Native results are per suite because runner output includes repeated checks across compiler options and inputs.

```powershell
$env:Path="C:\msys64\ucrt64\bin;$env:Path"
python -m compileall -q tools/bench                              # 0.198 s
python -m unittest discover -s tools/bench/tests -p "test_*.py" -v # 64 tests, 1.868 s
python tools/bench/native/run_crc_tests.py                       # 1.027 s
python tools/bench/native/run_demod_tests.py                     # 1.839 s
python tools/bench/native/run_scanner_tests.py                   # 28.381 s
python tools/bench/native/run_position_tests.py                  # 1.488 s
python tools/bench/native/run_beast_tests.py                     # 1.563 s
python tools/bench/native/replay_iq.py --self-test               # 57.376 s
node tools/bench/native/test_rf_window.js                        # 0.094 s
node tools/bench/native/test_public_map.js                       # 0.068 s
git -c core.safecrlf=false diff --check                          # 0.126 s
```

After removing trailing blank lines in the login harness and its test, syntax and all 64 tests passed again in 0.997 and 6.231 seconds respectively. Discovery covers login contention and failure injection, production controls and the startup vector. Host scheduling cannot establish P4 timing.

### Offline builds

Run in a separate activated SDK process. Preserve the original directories. Choose a fresh output prefix for any repeat.

```powershell
$py='C:\Espressif\tools\python\v6.0.3\venv\Scripts\python.exe'
$env:IDF_PATH='C:\esp\v6.0.3\esp-idf'
$env:IDF_COMPONENT_OFFLINE='1'
$env:IDF_CCACHE_ENABLE='0'
$env:CCACHE_DISABLE='1'
foreach ($mode in 'lan','vpn','maintenance') {
$d="sdkconfig.defaults;tools/validation/sdkconfig.p4-v3.defaults;tools/validation/sdkconfig.$(if($mode -eq 'lan'){'lan'}else{'vpn'}).defaults"
if($mode -eq 'maintenance'){$d+=';tools/validation/sdkconfig.maintenance.defaults'}
$b="kat-local/finalgate-$mode"
$s="$b.config"
if(Test-Path "$b*"){throw "Existing outputs"}
$t=[Diagnostics.Stopwatch]::StartNew()
& $py "$env:IDF_PATH/tools/idf.py" --no-ccache -B $b -D "SDKCONFIG=$s" -D "SDKCONFIG_DEFAULTS=$d" -D IDF_TARGET=esp32p4 build *> "$b.log"
"$mode build $LASTEXITCODE $($t.Elapsed.TotalSeconds)"
if($LASTEXITCODE -eq 0){& $py tools/validation/check_build.py $mode $s $b; "$mode validation $LASTEXITCODE"}else{Get-Content "$b.log" -Tail 10}
}
```

Each build and profile validator exited 0. The 3,145,728-byte application partition and 24,576-byte bootloader region are separate. Each bootloader used 23,936 bytes with only 640 bytes free. All profiles passed the [managed archive inventory](../THIRD_PARTY.md) and applicable routing checks. Compiler and linker logs showed no warnings or errors. SDK and OpenThread Git metadata probes reported dubious ownership. Builds completed offline without changing trust settings.

| Rebuild only | Seconds | Application bytes | Binary SHA-256 | ELF SHA-256 |
|---|---:|---:|---|---|
| lan | 155.904 | 1,182,896 (37.603%) | `c9b33738324c6cec6929f78d9538695c315376e6f6262ffc426978b0a7da61c5` | `8ff5c48b89587def8715ebdcaf78d4beaa5ccbaf9f5b88fb3ff6cdd8064dd88a` |
| vpn | 143.817 | 1,259,648 (40.043%) | `ea802ddf0f15f9760f4ff72005d2ce80355366c53dd16f86edaeea4a643f8481` | `d76116827cfb7441aad13915780447c9668a8e5795c9360f2b0724cf1faa4f0c` |
| maintenance | 142.348 | 1,260,064 (40.056%) | `8175cd08a3ff599002376d0e6788e9a434fffd75f2982422f7bb57b8bc24a193` | `19ef833aa2882cad2454769acadb1cf5fc3997329d27870ecf4029772581adb2` |

For each profile, the generated configuration matched the December 15 counterpart byte for byte. Comparing the nine nonempty allocated file-backed ELF sections by name, address and contents found differences only in `.flash.appdesc` (five bytes for maintenance). Application binary differences were confined to the build time/date field region, embedded ELF digest and trailing integrity bytes. Each binary's 32-byte field at offset 176 matched SHA-256 of its own ELF. This strongly corroborates the current firmware inputs but cannot reconstruct every historical source byte or establish binary identity. Only the preserved December 15 maintenance pair has the reported hardware evidence.
