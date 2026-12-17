#pragma once
#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>
#include "adsbin_types.h"
esp_err_t remote_beast_start(void);
/* Only enqueue validated 1090 MHz Mode-S frames; never block demod/decode. */
void remote_beast_offer(const modes_frame_t *frame);

/* Diagnostics task only. Consume interval peaks without clearing lifetime stats. */
typedef struct {
    uint32_t capture_age_us;
    uint32_t sender_gap_us;
} remote_beast_interval_t;
remote_beast_interval_t remote_beast_take_interval(void);

/* Read-only, lock-free counters for the web dashboard. */
typedef struct {
    bool enabled;
    bool connected;
    uint32_t sent;
    uint32_t dropped;
    uint32_t connect_attempts;
    uint32_t failures;
    uint32_t reconnects;
    uint32_t discarded_offline;
    uint32_t last_send_uptime_s;
    uint32_t queued;
    uint32_t queue_peak_sampled;
    uint32_t write_max_us;
    uint32_t queue_age_max_us;
    uint32_t sender_gap_max_us;
    uint32_t write_calls;
    uint32_t backpressure;
    uint32_t partial_writes;
    uint32_t failed_frames;
    uint32_t batches;
    uint32_t inflight;
    int last_socket_error;
} remote_beast_stats_t;
void remote_beast_get_stats(remote_beast_stats_t *out);

/* Local Beast timestamp policy, not remote MLAT synchronization status.
 * The build flag remains a capability gate; saved prerequisites are required. */
bool remote_beast_mlat_supported(void);
bool remote_beast_mlat_enabled(void);
const char *remote_beast_mlat_sync(void);
/* Called from the authenticated HTTP task; persists before publishing state. */
esp_err_t remote_beast_set_mlat_enabled(bool enabled);

/* Reload saved prerequisites and preferences after a successful config commit. */
void remote_beast_reload_policy(void);
bool remote_beast_destination_configured(void);
bool remote_beast_mlat_configured(void);
