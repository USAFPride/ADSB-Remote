# Legacy removal engineering record

Unreleased local branch `refactor/remove-remaining-legacy`. GitHub main and v1.0.0, local main and the peeled tag resolved to `382ff8bd52d515e2c5f29a3bf09f5a635f98e3ab`, tree `0d96c0868878488818ee03da079feff5cbb4d4d1`. The merge base was identical. The initial checkout was clean. GitHub reported no open PRs at inspection. The sandbox denied a worktree ref lock and direct Git network access, so a separate local clone and the GitHub connector supplied the checkout and live checks. No tag, release, trust setting, OpenVPN branch or hardware changed. The former OpenVPN plan was superseded by the [maintenance decision](DEVELOPMENT_ROADMAP.md).

## Source removal inventory

The changes to 37 C and header files add 185 lines and remove 2,080 relative to the tag. These figures include comments and do not establish authorship or licensing rights.

| Area | Removed or narrowed | Reference evidence and retained behavior |
|---|---|---|
| Inherited traffic | `traffic_get`, `traffic_snapshot`, `traffic_snapshot_t`, `traffic_count_with_position`, `traffic_clear`, `traffic_deinit`, `traffic_config_t.enable_sanity_filter`, `traffic_ingest_result_t` and the ingest output argument | No callers for the deleted reads or teardown. The traffic task discarded the result. Initialization still frees partial allocations. The map calls `traffic_iterate` and status uses the live count and statistics. New-fix counting, range, motion, invalid coordinate rejection, eviction and aging remain. |
| Shared observations | Message and target `on_ground` and `signal_level`, target `nic`, `nacp`, `first_seen_us`, message `type_code`, frame `preamble_score` and `signal_level` | No display or forwarding consumers. Type code is local to decoding. Preserve geometric altitude, range, bearing, categories, velocity, liveness, DSP level diagnostics and replay scoring. These are internal RAM records. |
| Inherited USB | `usb_rtlsdr_start_index`, `usb_rtlsdr_get_status_index`, `usb_rtlsdr_get_device_info_index`, `usb_rtlsdr_get_device_info`, `usb_rtlsdr_count`, `usb_rtlsdr_register_event_callback`, `usb_rtlsdr_reset_stats`, `usb_rtlsdr_stop`, event ID and callback types, device info and tuner types | Start is latched for later adoption. Serial status uses `usb_rtlsdr_active_count`. The uncalled explicit stop and its deferred flag were independent of internal cancellation, recovery and deinit. Keep the single slot, client callbacks, tuner probe, endpoint selection, watchdog, FIFO reset, pending I, loss quarantine and transfer scheduling. |
| USB settings and bookkeeping | Stream `device_index`, `center_freq_hz`, `sample_rate_sps`, duplicate device rate and frequency, `dev_addr`, `bulk_mps`, identity copy, `cfg_dirty_stop`, event context, debounce and overflow-only notification, unused PID, endpoint, GPIO, demod and tuner register constants | Main supplied the shared 1090 MHz and 2 MS/s constants. The driver now reads them directly. Overflow accounting, gain, trim and bias state remain. |
| Inherited status | `status_set_led`, `status_notify_traffic`, LED-only health publisher `status_set_health`, `status_led_t`, `status_pattern_t`, `status_health_t`, `status_config_t` and the argument to `status_init` | All three controls resolved LED GPIO to -1. Removed `ADSBIN_STATUS_LED_GPIO`, `ADSBIN_STATUS_LED_ACTIVE_LOW`, `led_power_gpio`, `led_traffic_gpio`, `leds_active_low`, optional `overtemp_warn_c`, `overtemp_crit_c`, `temp_sample_ms`, GPIO dependency, dual power/activity output, polarity, blink and pulse patterns. Stock thermal constants remain. Serial and dashboard health read live data independently. |
| Other inherited code | `CPR_BITS`, `modes_decode_extract_icao`, `modes_result_str`, `demod1090_reset_stats`, `adsbin_app_pipeline` and `ADSBIN_ERR_` suffixes `RING_OVERFLOW`, `BAD_CRC`, `CPR_INCOMPLETE`, `NO_RECEIVER_REF`, `TABLE_FULL` | The two used USB error numbers stay fixed. No standalone unused CRC polynomial or mask definition was found in this tag. Keep the active parity table, syndrome, correction lookup and raw CRC validation entry for untrusted frames. Keep DSP teardown and cache cleanup separate from the traffic singleton. |
| Unused decoder helpers | `demod1090_core_phase_eligible`, `modes_transport_unknown_icao` | No production or native references. The active phase retry and syndrome-aware check stay intact. The historical harness compiles the control dependencies directly from Git. |
| ADSB-Remote timing experiment | `ADSBIN_MLAT_CALIBRATE_THROUGHPUT`, IQ `cal_beast_ticks` and `cal_rate_sps`, `mlat_cal_` anchor sample/ticks, window sample/time and rate, rate statistic, scanner calibration arguments, update and conversion helpers, `CAL_SPS` | Disabled in every control. Preserve sample origins, invalidation, six ticks per pair modulo 2^48 and feedback. Historical findings remain in the timing record. No ordering change. |
| ADSB-Remote web experiment | Deleted `components/web_ui/web_ota.c`, `web_ota_register`, `web_ota_trial_start`, `web_auth_require_upload`, `device_security_schedule_restart`, `ADSBIN_WEB_SIGNED_OTA`, direct `app_update` requirement, binary upload branch, panel and trial/confirmation handlers | The released profiles lacked upload support but served update status. Removed GET and POST on `/api/system/ota` and POST on `/api/system/ota/confirm`. Retain authenticated JSON management, restart request handling, vault, loader protections and both application slots. |
| Windows helpers | Deleted `tools/set-target.bat`, `tools/build.bat`, `tools/flash.bat`, `tools/bfm.bat` | The profile builder sets the target and runs the validators. Generic flashing is outside the maintenance procedure. Monitor and QC utilities remain. |

These are all deleted files. Remaining inherited foundations include shared types, configuration, receiver reference, USB/tuner control, detection, Mode S decoding, CPR, traffic, thermal monitoring, Wi-Fi setup and application wiring. See [notices](../THIRD_PARTY.md). No regression was retired.

## Resource comparison

Use the preserved v1.0.0 application ZIP verified against its SHA256SUMS and clean local builds of the tag. The published sizes matched the local controls. Published ELF identifiers come from the image descriptors. Local ELF digests were computed independently and matched the corresponding descriptors. Build metadata can change digests. DRAM sums ELF .dram0.data, .dram0.bss and .noinit. IRAM sums .iram0.text and .iram0.text_end. Values are bytes, with partition use based on 3,145,728 bytes.

| Profile | Application | Static DRAM | IRAM | Partition use |
|---|---|---|---|---|
| lan | 1,183,152 to 1,175,008 (-8,144) | 52,576 to 52,440 (-136) | 74,496 to 74,496 (+0) | 37.61% to 37.35% |
| vpn | 1,259,856 to 1,251,712 (-8,144) | 56,064 to 55,920 (-144) | 74,496 to 74,496 (+0) | 40.05% to 39.79% |
| maintenance | 1,260,272 to 1,252,112 (-8,160) | 56,064 to 55,928 (-136) | 74,496 to 74,496 (+0) | 40.06% to 39.80% |

| Image | Application SHA-256 | ELF SHA-256 |
|---|---|---|
| lan Published | 28e56fb8c1452a18b345d12833d57cc5c855b5aa68623d907286641d7c53779c | 4931e442ca60fc52133f207ec76ef51eeb52a2d068f2400313c485382ec19ae6 |
| lan Control | 7be863d02b87d20fb8540b5ce7bb190ef79ce68f9b25b25faf5ce89da6d5b321 | 9f8c2689faa9d431b0fc0ef40582dce66f264f2cad51c4da9608dbfa93247399 |
| lan Candidate | 1f99d4dd33030c990b895ff07e8e3b5f96fef45983b1da26bfa88145628cf32c | b7a1d49c56e5238938c09fc96da994f669246dce7e92dc59a2e0882074d2cc29 |
| vpn Published | a099ee3ee5be86469417171d8ed8440179002f20483970047d8dcb78e0dc3d66 | 49f821eb7c31b4ced7a72b7fbbe9b303ea2be1ce2eb55472764ea01c30b1fea3 |
| vpn Control | 0af6348e8af6e47363fc95b18302f3a8c2f74be323618e6ff9fc51d8a46a1c29 | e81bdc942c308ab6361567fe708cce060b35fa3dbea523e3db4bd2fb131a0bb3 |
| vpn Candidate | 59ebafe25b5ae4d626e85853c748f634022ac071cef8868b58f8526e76721bd1 | 43f2ff7ddf2046f0d3980e3950c003ecc1cbc85fb86bf24c624591346a9f28bc |
| maintenance Published | 7477f545fdf50e1c9bdafe9d8e0925172068373ccbca257dde705ba2b4873e6c | db92f80f2ea04a90da1ba906fd0779563d095c5b3c47928cb9265f42c24b47e4 |
| maintenance Control | 8dcca3954306bd2b5ce93d05d0d5fd67b93d4d920be9c3f9180a5697384e765f | 19138fef1add3f9adbc0a1454197f3ffd2ddbf8584de72a8bc3ab37b5748e252 |
| maintenance Candidate | 5acef661282bd3364df1b7a665f366a7ce188dba9a64005d77db6035985c7125 | 7f250a9599f3a9880b7dd52e340b7796c6c8eb0d0aef811bc3c54a4df910b9b6 |

Functions removed from all three application ELFs include

`bootloader_common_get_active_otadata`, `bootloader_common_ota_select_crc`, `bootloader_common_ota_select_invalid`, `bootloader_common_ota_select_valid`, `bootloader_common_select_otadata`, `emit_event`, `esp_ota_get_app_partition_count`, `esp_ota_get_boot_partition`, `esp_ota_get_next_update_partition`, `esp_ota_get_state_partition`, `esp_partition_verify`, `esp_partition_verify_err`, `find_default_boot_partition`, `is_ota_partition`, `ota_status`, `pending_trial`, `read_otadata`, `require_session`, `same_origin_type`, `status_base_level`, `status_cfg_from_kconfig`, `status_configure_led_gpio`, `status_drive_led`, `status_notify_traffic`, `status_render_led`, `status_render_tick`, `status_set_health`, `stop_streaming_locked`, `usb_rtlsdr_get_status_index`, `web_ota_register`, `web_ota_trial_start`.

The application map archive sets were unchanged. The web OTA object disappeared but SDK archives including libapp_update.a remain in the maps. Uncalled public helpers already discarded by the linker do not count as linked savings. Maintenance now spans 306 sectors of 4 KiB against 308 in the verified 1,260,064-byte rollback application. Do not use the old equal-extent procedure.

No production task or stack allocation was removed. The trial task was excluded in all three controls. The Core 1 priority-1 status task keeps its 3,072-byte stack. Scheduled iterations fall from 20 to 1 per second, an estimate of 19 fewer periodic wakeups per second with the same immediate first reading. No on-target CPU, heap, temperature or RF performance claim follows.

## Software validation

Run from an activated ESP-IDF 6.0.3 shell with MSYS2 UCRT64 GCC and Node. The offline build used the existing nine managed packages. Control directories were `build-base-$mode` and final directories `build-validation-v1-$mode`, each with its own .config. The control used the same profile arguments as the final helper. Compiler caching was disabled. The intermediate development builds are excluded from the comparison.

~~~powershell
$env:IDF_COMPONENT_OFFLINE = '1'
$env:IDF_CCACHE_ENABLE = '0'
$env:CCACHE_DISABLE = '1'
$env:PYTHONUTF8 = '1'
python "$env:IDF_PATH/tools/idf.py" --version
python -m compileall -q tools/bench
python -m unittest discover -s tools/bench/tests -p "test_*.py" -v
foreach ($suite in 'crc','demod','scanner','usb','storage','stream','unified','position','receiver','policy','beast') {
    python "tools/bench/native/run_${suite}_tests.py"
    if ($LASTEXITCODE) { throw "Failed $suite" }
}
python tools/bench/native/replay_iq.py --self-test
node tools/bench/native/test_rf_window.js
node tools/bench/native/test_public_map.js
python tools/bench/native/run_stream_tests.py --noise
python tools/bench/native/run_policy_tests.py --release
python tools/bench/native/compare_release.py $privateManifest
python tools/validation/test_matrix_rollback.py $archive
python tools/validation/verify_rollback.py $archive
foreach ($mode in 'lan','vpn','maintenance') {
    powershell.exe -NoProfile -File ./tools/validation/build_hardening.ps1 $mode
    if ($LASTEXITCODE) { throw "Failed $mode" }
}
git diff --check v1.0.0
~~~

Supply the private four-record manifest and verified recovery archive externally. The release comparator requires the local tag history. The CI workflow runs the host checks without private files. Results below are local.

- Syntax and all 64 Python tests passed. Native CRC, demodulation, scanner, positioning, Beast encoding, order, feedback freshness, four importer tests and synthetic clean, weak and noise replay passed. RF-window and map JavaScript tests passed.
- USB pressure, ownership, fault, gap and rearm tests passed with zero corrupt splits in 32,767. All 127 DF11 and 239 DF17 split positions passed at three pressures. Four noise families of 250 million pairs each emitted zero frames.
- Four independent 480,000,000-byte capture checksums passed. In manifest order 481, 3,694, 2,857 and 2,900 events matched, all 9,932 in insertion order with origin, payload, recovery flag, score, level, clock validity, ticks and escaped Beast bytes. The probe checks each tick before the encoder comparison. No captures or raw events are included.
- Tests passed for invalid positions, motion, range, stale fixes, altitude type, eviction, expiry, sensor failure, peak and thermal hysteresis. The storage harness passed 20,796 simulated reboot observations. Typed mock NVS round trips passed from release through candidate and back. Synthetic management tests covered host, origin, content, session, account and local access checks. WireGuard route and ingress stubs passed. The rollback matrix and archive-only verifier passed. The first rollback invocation omitted the archive and the initial policy fixture missed an include directory. Both were corrected.
- All profile checks cover P4 revision floor 301, 400 MHz, unchanged partition bytes and production options. VPN and Maintenance validate lwIP hooks and permitted-source capacity. Lock SHA-256 `d085294bc295e4a437da2810a2f3678adbe07670578fc70f35804b8a47e9e473` and 2,200 package files verified. The [managed packages](../THIRD_PARTY.md) are libsodium 1.10021.12, WireGuard 0.4.8, cJSON 1.7.19~2, EPPP link 1.1.6, ESP Hosted 2.13.1, serial slave link 1.1.2, Wi-Fi remote 1.6.5, USB 1.6.1 and Wi-Fi remote over EPPP 0.3.3. The build logs showed no compiler errors or warnings. The standalone component validator warned of unknown IDF context. Target checks passed independently. Git ownership prevented SDK and lwIP rev-parse and SDK/OpenThread build metadata queries. Read-only HEAD files recorded SDK `76f5dedd9950a3012fee8fb7d5586df21fc67802` and lwIP `c6f2f878e7b0f86033214b85547d579be43351e3`. Trust settings were unchanged.

Hosted CI, live routing, flash persistence, USB hardware, thermal behavior, soak and rollback remain untested. The [hardware procedure](HARDWARE_VALIDATION.md#cleanup-acceptance-and-rollback-in-powershell-ise) stops on loader, tail or sector mismatch. The release and rollback archive are distinct. No device work or publication is authorized.
