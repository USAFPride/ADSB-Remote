idf_component_register(
    SRCS        "status.c"
    INCLUDE_DIRS "include"
    # All requires are PRIVATE: the public header (status.h) pulls in only
    # esp_err.h, which IDF supplies transitively, so nothing leaks into our ABI.
    #   esp_driver_tsens -> ESP32-P4 internal die-temperature sensor (split out of
    #                       the legacy `driver` umbrella in recent IDF; required
    #                       explicitly so this builds cleanly across IDF versions)
    #   esp_timer        -> backs adsbin_now_us() pulled in via adsbin_types.h
    #   common           -> adsbin_types.h (ADSBIN_CORE_*, adsbin_now_us), .c only
    #   freertos         -> watchdog task + portMUX temperature spinlock
    PRIV_REQUIRES esp_driver_tsens esp_timer common freertos
)
