# ─────────────────────────────────────────────────────────────────────────────
#  components/config — NVS-backed persistent settings
#
#  Owns adsbin_config_t. Foundational: depended on by receiver_ref, traffic,
#  and usb_rtlsdr. Keep its own REQUIRES minimal to avoid cycles.
# ─────────────────────────────────────────────────────────────────────────────
idf_component_register(
    SRCS        "adsbin_config.c"
    INCLUDE_DIRS "include"
    # ── Private deps only — config is a true leaf and must add NO dependency on
    #    any consumer component, or it would form a cycle (receiver_ref/traffic
    #    all REQUIRE config). ────────────────────────────────────────────────
    PRIV_REQUIRES
        nvs_flash    # persistent storage backend (NVS)
        common       # shared ABI: adsbin_err.h (adsbin_err_to_str) used in .c
)
