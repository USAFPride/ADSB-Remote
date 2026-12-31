# Production acceptance

The historical release used a random per-device WPA2 setup AP credential. Updated firmware retains that credential on upgrade; new installations and factory resets use `ADSBin!!` until changed in authenticated System > Security. The physical +APCODE command still retrieves an unsaved legacy generated credential. Do not include its output in support logs. Existing administration and upstream network credentials are preserved. HTTP management remains trusted-network only; WireGuard protects the configured remote route. The reversible AES-GCM vault does not protect against physical flash extraction. Hardware-backed encryption and secure boot are deferred under the accepted threat model; no eFuse programming is performed.

## Hardware gates

- Verify configured device boots, upstream DHCP, dashboard login and Beast connection without re-entering saved settings.
- Verify setup AP rejects unauthenticated association, accepts the local UART credential, and permits authenticated provisioning. Verify invalid upstream credentials restore the previous network. Verify a fresh/reset unit can be claimed only through the protected AP; use a spare board or backed-up test device for reset.
- Disconnect and restore upstream Wi-Fi, then disable and restore the VPN peer. Check automatic reconnect, bounded queue handling, no stale replay, and local dashboard availability. Compare receiver and bridge counters; confirm PiAware MLAT synchronized using actual feeder status, not just a VPN handshake.
- Observe monotonic diagnostic intervals and report duration. A delayed task wakeup is not proof of RF loss; inspect USB, DSP and forwarding counters independently.
- Verify C6 firmware against the board vendor's exact revision and matching ESP-Hosted host protocol before any coprocessor update. Capture backup and rollback instructions first. Existing mismatch warning remains a release caveat until resolved. Do not flash a generic C6 image.
- Run overnight soak; inspect minimum and final heap, USB gaps, pressure, local and Beast drops, reconnects and timestamp continuity. Keep all deployment addresses, keys, credentials and receiver coordinates out of public artifacts.

## Accepted credential-storage threat model (2D)

Hardware-backed NVS encryption, full flash encryption, secure boot and permanent debug restrictions are optional future enhancements, not release gates for this deployment. Retain AES-256-GCM secret storage and PBKDF2-HMAC-SHA256 administrator password hashing at 200,000 rounds. No eFuse writes, partition changes or HTTPS. The encryption key resides in ordinary NVS; physical flash extraction or unauthorized firmware can recover secrets. Local HTTP can expose credentials to an observer on the management path. Use trusted management networks, unique per-device VPN credentials, restricted destination/port firewall policies and an isolated Wi-Fi network. Revoke the peer and rotate affected credentials if a device is lost. Protect backups and physical UART access. Do not claim resistance to physical extraction.

NVS initialization errors must preserve the existing partition rather than silently erase credentials. Deliberate physical factory reset remains supported. A fresh claim/reset test on a spare or securely backed-up device remains an acceptance gate.

## C6 recovery gate (2E)

Board: Waveshare ESP32-P4-WIFI6-DEV-KIT. Vendor [FAQ](https://docs.waveshare.com/ESP32-P4-WIFI6-DEV-KIT/FAQ) and [board documentation](https://www.waveshare.com/wiki/ESP32-P4-WIFI6-DEV-KIT). The reported coprocessor version 0.0.0 is not proof of the actual installed version. Current P4 runtime reports host 2.13.0; manifest pins package 2.13.1. Preserve the working image. Identify exact board revision, factory C6 image and flash layout, confirm vendor-supported programming access and recovery procedure, and verify a backup before selecting a matching ESP-Hosted slave build. Do not flash a generic C6 image or infer compatibility from package version alone. After a supported update validate SDIO transport and buffer metadata, AP and station, Wi-Fi rollback/recovery, VPN, Beast, MLAT, and USB continuity. No coprocessor update is performed by this commit.

## Diagnostic acceptance (2F)

Boot timing separates password KDF and AEAD self-test time; no security rounds changed. Late diagnostic wakeups now report elapsed FreeRTOS ticks, delay count and longest individual wall-clock sleep. Compare tick elapsed time with monotonic elapsed time before attributing a delay to task starvation or tick loss. Do not raise diagnostic task priority without evidence or change RF task affinity. Record USB/DSP/Beast drops and MLAT successes independently. Raw third-party logs still require local review before sharing.

## Consolidated acceptance (2G)

Baseline d7bace2: operator confirmed clean web interface, Beast and MLAT recovery, synchronized feedback; serial capture showed 11/11 successful polls, no reported USB/DSP/Beast drops, and one delayed diagnostic wakeup. All three build profiles and offline tests passed for that baseline. These results do not validate subsequent firmware. Record the exact flashed commit and CI result, verify existing credentials and UI, repeat interrupted Wi-Fi/VPN/feedback and reboot checks, then run 12–24 hours uninterrupted. Compare RF sample rate, drop counters, memory floor, MLAT synchronization and recurring out-of-order timestamps. Factory reset on a spare or recoverable device and C6 recovery remain unverified. Do not claim full hardware acceptance until these checks are documented; C6 mismatch remains a known caveat, not evidence of a failed RF pipeline.

## PR 31 hardware checklist

Record pass, fail or untested for each item. Identify the exact source revision, local changes, image digest, IDF version, P4 revision, profile and elapsed time. Record sanitized counts and timings only. Obtain separate authorization for device, network and reset operations.

- [ ] Boot an already configured receiver. Record both crypto timing fields, time to dashboard and first Beast connection. Compare with the earlier 12,544 ms observation under matching conditions. Verify a correct password works, an incorrect one fails and saved credentials survive restart.
- [ ] Verify protected AP association and physical credential retrieval privately. Check invalid console input cannot dispatch a suffix. On an authorized test unit verify password change, session invalidation, provisioning rollback and physical reset. Never reset an in-service unit for this check.
- [ ] Check public map origin, positions, track expiry and bounded health. Check logged-out, wrong-origin and expired sessions cannot read diagnostics or change mode. Verify private status and settings stay private.
- [ ] In System refresh diagnostics, apply each mode, inspect at least two complete reporting intervals, then reboot from Debug and confirm Normal. Check late-wakeup warnings, startup timing and MLAT feedback remain available. Review serial output and diagnostic downloads locally for sensitive values.
- [ ] On each applicable profile verify station reconnect, dashboard availability, USB unplug/replug, Beast reconnect, queue recovery and absence of stale replay. Verify LAN has no VPN capability, VPN restricts routes and maintenance allows only the configured management peer.
- [ ] With authorized downstream observation, compare actual MLAT synchronization, feedback freshness, loss and recovery. Record timestamp anomalies independently. Leave timestamp ordering and C6 firmware unchanged.
- [ ] Run 12–24 hours uninterrupted on the candidate. Record sample rate, validated frames, USB/DSP/queue/Beast loss, reconnects, heap minimum, largest free block, task delays and reset reason. Investigate unexplained drops, recurring timing errors, resets or declining memory before acceptance.
- [ ] Record the C6 version warning, untested recovery cases, CI results and operator disposition. Keep advanced demodulation deferred until PR #31 acceptance and merge.

## SDIO receive queue follow-up

The December 13–15 maintenance soak included one reported SDIO receive queue error. No timestamp, recurrence pattern or direct association with frame queue loss was established. Treat the Hosted SDIO receive queue separately from the USB IQ ring, validated frame queue and TCP sender queue. During the [retest](HARDWARE_VALIDATION.md#login-isolation-acceptance) record sanitized event counts and times alongside station, VPN, feedback and Beast behavior. Keep the C6 image intact. Version identification, board-specific backup and recovery remain deferred under the C6 recovery gate.

## PR 31 extended reliability acceptance

**Passed for the tested maintenance image, December 15–17, 2026.** The operator supplied aggregate results independently calculated in ChatGPT from 280,155 serial log lines. This record uses those aggregates without importing the log. The receiver ran 48 h 6 min 59 s without an unexpected reboot. This satisfies the operator's 48–50 h reliability gate. The earlier plan targeted a full 50 h 16 min and no unplanned reconnects. The shorter run included one spontaneous outage, accounted for below. This disposition covers sustained operation and login isolation only. Other checklist items require their own evidence.

The December 15 local build used ESP-IDF 6.0.3, ESP32-P4 minimum revision 3.01 and the maintenance overlay on VPN. It identified itself as `ba05628-dirty` at base `ba05628a7bc02795271f726ee36998fec557d6fd` with uncommitted PR changes including login isolation. The preserved pair in `kat-local/reliability31-maintenance` matches the local validation record.

| Artifact | SHA-256 |
|---|---|
| adsbin.elf (operator-identified) | `8B500DBFE194EADDBC8336470698B970EB3B4A9BF29B5B899904919D90E78E22` |
| adsbin.bin (1,260,064 bytes) | `1E8EBA7556D71382F91A71343FBEBEEAD4AD1771A5746CDD9E7CD60814ADF36C` |

The dirty version cannot uniquely identify a source tree. No contemporaneous clean commit or complete hashed source snapshot was supplied. See [local validation](HARDWARE_VALIDATION.md#pr-31-final-local-validation) for the separate rebuild. No subsequent artifact inherits this hardware result.

### Acquisition and processing

| Measure | Result |
|---|---|
| RF windows and validated Mode S/ADS-B frames | 17,316 windows, 4,168,227 frames |
| USB transfers and bytes | 21,139,277 transfers, 692,691,828,736 bytes |
| IQ pairs and mean sample rate | 346,345,914,368 pairs, 1,999,987 SPS |
| Valid frames/s | 24.07 average, 105.39 peak |
| USB intervals | 8.192 ms mean, 10.140 ms maximum, zero over 12 ms |
| USB, DSP, frame queue and local traffic drops | Zero each |
| Incomplete frames, short transfers, resubmission failures and demodulation pressure events | Zero each |
| Sampled peak depths | Frame queue 17/256, Beast 5 |
| Demodulation stack headroom | 2,052 bytes |

Rates above are the supplied averages. Dividing the reported totals by all 173,219 seconds of uptime gives 1,999,468 SPS and 24.063 frames/s. Exact averaging intervals are unavailable.

The [prior 50 h 16 min run](PERFORMANCE_BASELINE.md) saw about 4.115 million validated frames and 599 frame queue drops in two bursts. Neither loss burst pattern nor the previously observed authentication-associated stalls recurred. Maximum observed Beast queue age fell from 14,844.231 ms to 184.735 ms, about 98.76%. Durations, traffic volumes and conditions were comparable but unequal. These observations do not prove a single cause for the earlier stalls.

### Login isolation and forwarding

All 11 completed authentications dispatched completion and released the request. Ten overlapped Debug windows. Duration ranged from 15.506 to 19.002 s with 6,176 bytes of worker stack headroom. During monitored login windows there were zero frame queue drops and maximum Beast age was 45.357 ms (8.466 ms for the final operation's overlapping windows). The operator confirmed continuing public map updates. Window maxima include other work in those windows.

Traffic accepted and processed 4,168,121 frames. Beast sent 4,168,108 (99.99969% within complete traffic windows). The other 13 occurred offline. Beast recorded zero queue drops, backpressure events, partial writes or failed frame writes. RF and traffic reporting windows have different boundaries. Subtracting the two totals does not measure loss.

### December 16 network recovery

| Time | Event | Elapsed |
|---|---|---|
| 03:00:28 | Wi-Fi disconnected, reason 4 | 0 s |
| 03:00:32 | Reassociated | 4 s |
| 03:00:33 | DHCP acquired | 5 s |
| 03:00:35 | WireGuard handshake | 7 s |
| 03:00:36 | Beast TCP reconnected | 8 s |
| 03:00:39 | MLAT feedback restored | ~11 s |

Acquisition and demodulation continued without internal drops. The cause remains unknown. The second 24 hours had no further Wi-Fi disconnects, Beast reconnects or offline frames.

### Memory in bytes

| Measure | Initial | 24 h | Final |
|---|---:|---:|---:|
| Free internal heap | 171,111 | 169,911 | 169,911 |
| Largest internal block | 129,024 | Unreported | 124,928 |
| Free PSRAM | 33,206,684 | Unreported | 33,206,856 |
| Largest PSRAM block | 33,030,144 | Unreported | 33,030,144 |

Minimum-ever internal heap was 135,192 bytes. A sampled dip to 162,091 free and 94,208 largest internal block recovered by the next ten-second window. No progressive leak or lasting fragmentation was observed. Other workloads or longer runs could reveal leaks.

### Feedback and remaining observations

MLAT finished synchronized. Of 16,798 attempts, 16,767 succeeded (~99.815%) and 31 failed. One coincided with the December 16 outage. Thirty occurred around 00:30–04:39 on December 17, predominantly `reply_missing_or_invalid`, with one `tcp_connect_wait`. Successful replies resumed automatically within about 10–23 s of logged failures. The December 17 events had no corresponding Beast reconnects or RF drops. Missing or invalid responses leave synchronization unconfirmed. Low traffic can affect synchronization but cannot explain communication failures on this evidence.

Defer separate DietPi investigation to correlate sanitized poll stages with service availability, response validity and network timing under separate authorization. Keep timestamp ordering unchanged. The existing C6 compatibility warning, occasional HTTP client socket warnings, missing favicon and Apple touch icon requests, and slow isolated password verification remain observations. The log review recommended no firmware change.

## Release evidence for v1.0.0

| Evidence | What it supports |
|---|---|
| Earlier RC2 startup and monitoring | The receiver started and monitoring was established. The Hosted warning displayed host 2.13.0 versus coprocessor 0.0.0, missing transport size, unknown transmit-buffer count and dynamic host receive allocation. These messages do not establish the installed C6 version. No continuous serial record or missing counter values are inferred. |
| Operator report | 23 hours without reboot and all expected services operational. The operator accepted RC2 endurance with incomplete logging. Do not round up to 24 hours. |
| Earlier field testing | The December 15–17 observations above apply to the earlier maintenance image only. |
| Offline and modeled | Replay checks the decoder on fixed inputs. USB and storage fault fixtures model failures. Neither reproduces receiver scheduling or physical power loss. |
| Untested | The final branded images have no new on-device acceptance. Hardware recovery, sustained resource margins and a complete 24-hour record require separate evidence. |

The factory C6 remains unchanged. Accept its unresolved startup warning for this release. Neither experimental C6 image nor the temporary SDIO updater belongs in the release.

## Historical rollback correction

Two preserved 3 MiB slot reads agree. The 1,260,064-byte original application prefix matches the archived application. The remainder contained 1,315,499 bytes other than 0xFF. Preserve that data. The preinstallation validator assumed an entirely erased tail and the archived loader, so that validator cannot establish a pass for the historical device capture.

The 23,936-byte installed bootloader readback matched the earlier build-validation-maint loader byte for byte (SHA-256 81d4e8813beedb9660140c7136d4d632edc1344760dac8501846a83d21545b80). It differed from the rollback archive loader (b1f4b3af7d3db71bc9394fa5a9c4e739a40edcf07f061e7f77dc955bc2f33296). Six timestamp digits differ before the checksum and image digest. This finding describes historical bytes only.

Do not relax the validator or treat an unexpected tail as disposable. For future work stop on mismatch, verify the actual device, security state, bootloader, selected slot, table and OTA records independently, and require two matching complete readbacks, independent recovery and a reviewed restoration plan for every affected sector including tail data. Verify full restoration byte for byte. An application rollback cannot undo credential changes.

## December 2026 post-cleanup hardware acceptance

**Disposition: accepted for continued production operation on the single tested receiver, by operator decision on December 21, 2026.** This is a local hardware acceptance of the exact Maintenance build below, not a new release or a blanket acceptance of other images or installations.

### Build and installation identity

| Item | Verified result |
|---|---|
| Clean GitHub source | `392b380cc8020b3b0e4de56d787c9d44f63f2bd2` |
| Main CI | [50699334330](https://github.com/USAFPride/ADSB-Remote/actions/runs/50699334330), successful |
| Board and build | Waveshare ESP32-P4-WIFI6-DEV-KIT, silicon revision 3.2, 400 MHz, ESP-IDF 6.0.3; Maintenance profile; app version 1.0.0 |
| Application size | 1,252,112 bytes of 3,145,728 |
| Application SHA-256 | `e08279b102a1809cea89503fc9b1161a89297460a12623e101b99575bdb69223` |
| ELF SHA-256 | `d90aebc60841e7b47dbe4c5de9f69d62af3eeb8b6a0bf5f9663988ac07456218` |
| Build checks | Dependency lock, 2,200 managed-component files, resolved configuration, image integrity and embedded ELF identity passed |

The earlier strict archive comparison remained inapplicable because of the historical loader discrepancy and non-erased application tail. Separately authorized preinstallation inspection identified the installed loader and selected application, verified settled OTA selection and the partition table, and obtained two identical full-slot readbacks. Independent protected copies were hash-verified. The approved application-only installation accounted for its changed sector extent and preserved the remainder of the affected final sector and subsequent bytes. Full-slot readback matched the installation plan; loader, table and OTA metadata were unchanged. Startup confirmed the expected application identity. A restoration image was prepared and verified offline; actual restoration was not required or exercised. This does not relax the strict historical validator or authorize reuse of this procedure on a different device or image.

### Operational checks

The operator confirmed all eight non-disruptive functional checks and all six revised network recovery checks passed. The accepted scope included management authentication and logout, public map, retained settings, downstream Beast/FlightAware and MLAT operation, Wi-Fi and WireGuard recovery without cleartext fallback, and no unexpected restart during the checks. USB removal/reinsertion is outside the agreed acceptance scope. No factory reset, C6 update or physical USB fault trial was conducted.

### Observed endurance and detailed telemetry

Normal-mode evidence covered uptime through about 10 h 28 min, with 628 reporting windows, 375,086 cumulative validated frames, zero reported internal RF/traffic drops and 3,653 successful MLAT feedback requests out of 3,653. Detailed reporting later covered approximately 18 h 47 min through 20 h 40 min 48 s of receiver uptime. The 683 complete detailed windows totaled about 1 h 53 min 50 s; they are not a continuous record of the entire uptime.

| Detailed-window measure | Observed result |
|---|---|
| Validated RF frames | 172,190 |
| Traffic offered, processed and Beast sent | 172,189 each; separate RF and traffic reporting boundaries |
| USB, DSP, frame, local and Beast drops | 0 each |
| Beast offline frames | 0; connected in all 683 windows |
| Sample rate | 1,999,980 SPS mean; 1,998,076–2,001,845 observed range |
| Peak valid frames/s | 82.39 |
| Maximum sampled frame queue depth | 6 |
| Maximum decode / Beast age | 81.261 / 82.135 ms |
| Free internal heap, first / last | 178,767 / 178,767 bytes; sampled minimum 178,639; largest block 135,168 unchanged |
| Free PSRAM, first / last | 33,207,736 / 33,207,740 bytes; largest block 33,030,144 unchanged |
| Cumulative MLAT feedback at final report | 7,229 successes / 7,229 attempts |

No sustained memory decline or forwarding loss was observed in the detailed windows. Minimum-ever internal free heap declined from 149,660 to 148,688 bytes during that interval; this is a high-water statistic, not evidence of a continuing leak. Synchronization state was not continuously established by the captured logs. The operator observed coincident periods with no aircraft on this receiver and an independent production receiver, aligned with MLAT synchronization changes. This observation is consistent with limited traffic but does not prove causation.

### Operator acceptance and limitations

- Sustained MLAT operation is accepted by operator assumption, not as a demonstrated uninterrupted synchronization record; feedback success is distinct from synchronization.
- Temperature stability is operator-confirmed; no further temperature testing was requested.
- The planned 24-hour and extended 48–50-hour soak thresholds and incomplete matched performance comparison were waived for this installation, not recorded as passed. Historical extended reliability results remain specific to their original images.
- USB removal was excluded from scope; physical factory reset, spare-device claim and actual rollback remain unverified for this image. Factory C6 warning remains an accepted unresolved limitation.
- No further hardware testing, firmware change, rebuild, reflash or release is required for this closeout. Preserve private evidence and recovery copies. Future installations still require their own review and applicable gates.

The published `v1.0.0` tag and its application archive remain distinct from this locally built post-release Maintenance image. This record supports only the tested ground receiver deployment; it is not aviation safety certification.

## December 26 AP password and Maintenance restoration acceptance

The operator reported successful startup and all seven hardware functional checks passing for the application-only installation. The reported checks include password replacement, iPhone AP connectivity, continuous receiver services, reboot persistence, and rejection of the previous AP password. The AP password implementation uses authenticated management and retains the device-generated credential until changed.

| Evidence | SHA-256 |
|---|---|
| Installed candidate application, 1,257,920 bytes | `27e145f80b796fab4759de39b92ef41f3838294a80cc28b0f39a6aaceb47bc4c` |
| Two matching prior full-slot backups | `60a1051aeddc98893bf2f92a7198d37daa369c6796c12e32c1b614971869fbc7` |
| Expected full slot and post-install readback | `f3c06a4cad04fb9c1d501072ed3148326281db79a60fa9358b9bc3cc5adf6d67` |

The local binary hashes were checked against the retained artifacts. The startup and functional results are operator-reported. This acceptance applies to this candidate and receiver, with the December 20 Maintenance configuration restored. No credentials, raw captures, or backup images are included in the repository.


## December 28 default setup AP password acceptance

The operator reported that all ten functional hardware acceptance checks passed for the Maintenance application-only installation. Coverage included full-slot readback verification, startup validation, AP password persistence and the default-password dashboard warning, iPhone connectivity, local and WireGuard dashboard access, Beast forwarding, MLAT synchronization, and USB stability. USB operated at 1,999,994 samples/sec with zero drops.

| Evidence | Result |
|---|---|
| Application SHA-256 | `F7614A1293C2DBC3398F9BE117CA3F9B0CB5CF19F603431FD86DE410A734B0F0` |
| Installation payload SHA-256 | `87682CB980A349C53387BB352EDAA5F1E0236CFA30D3B81A8B8FD0C03542705E` |
| Expected and verified full-slot SHA-256 | `28EB4A5987160974A8624BF2E303F88E511E921C76A7A85765DE0C07EF0597AF` |
| Firmware compile time | Dec 28 2026 09:43:22 |
| ELF SHA-256 prefix | `63a542c2f` |
| USB sample rate and drops | 1,999,994 samples/sec; zero drops |

Fresh installation and physical factory-reset behavior are covered by automated regression tests. Neither was hardware-tested on the production receiver. Existing deferred soak, recovery, and factory C6 findings remain in force.

## December 31 remote field validation

The operator reported successful operation at a geographically separate site, including WireGuard connectivity, authenticated remote administration and FlightAware MLAT synchronization after correcting the registered antenna location and elevation in My ADS-B. The dedicated DietPi bridge and PiAware relay had no explicit geographic environment settings in the reported inspection; no DietPi location changes were required for this configuration.

This is an operator-reported functional field observation, not a new image acceptance or continuous synchronization measurement. The exact running image digest and observation duration were not supplied for this field test. Other feeding services and centralized Ultrafeeder MLAT were not field-tested. No deployment coordinates, endpoints or credentials are recorded. See [receiver location and MLAT](REMOTE_RECEIVER.md#receiver-location-and-mlat).
