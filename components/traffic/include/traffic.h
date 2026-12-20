/**
 * @file    traffic.h
 * @brief   Traffic table manager — public contract.
 *
 * @details
 *   Maintains the set of currently-tracked aircraft, keyed by 24-bit ICAO. It
 *   merges decoded ::adsb_msg_t updates into per-target ::traffic_target_t
 *   records, ages out stale targets, rejects invalid geographic positions, and
 *   serves consistent snapshots to the map.
 *
 *   Positions arrive ALREADY RESOLVED (modes_decode owns CPR), so traffic stores
 *   absolute lat/lon and never holds even/odd CPR state.
 *
 * @par Time base
 *   Microseconds (::adsbin_now_us()) everywhere, matching adsb_msg_t.rx_time_us
 *   and the *_us fields of traffic_target_t. No millisecond conversions cross
 *   this boundary.
 *
 * @par Core affinity / threading
 *   Core 1 (::ADSBIN_CORE_DECODE). traffic_ingest is the single writer (the
 *   traffic task). The map reads via
 *   traffic_iterate (callback under the lock). All are serialized by a per-
 *   instance mutex; the lock is NEVER taken from Core 0 and critical sections
 *   stay short (no logging / I/O under the lock).
 *
 * @copyright Novabox / ADSBin. Receive-only, experimental, non-certified.
 */
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "esp_err.h"
#include "adsbin_types.h"   /* adsb_msg_t, traffic_target_t */
#include "receiver_ref.h"        /* receiver_ref_t */

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Opaque traffic-manager instance. */
typedef struct traffic_mgr_s *traffic_handle_t;

/** @brief Configuration (traffic_init). Use traffic_config_default() first. */
typedef struct {
    uint16_t max_targets;          /**< Table capacity. Default 256; oldest
                                        last_seen evicted when full.            */
    uint32_t expiry_ms;            /**< Drop a target unheard for this long.
                                        Default 60000.                          */
    uint32_t position_stale_ms;    /**< Clear position (keep target) if the fix
                                        is older than this. Default 30000.      */
} traffic_config_t;

/** @brief Cumulative diagnostic counters (traffic_get_stats). */
typedef struct {
    uint64_t total_ingested;
    uint64_t total_new;
    uint64_t total_updated;
    uint64_t total_position_fixes;
    uint64_t filtered_sanity;
    uint64_t filtered_range;
    uint64_t filtered_motion;
    uint64_t total_expired;
    uint16_t peak_live_count;
    uint16_t current_live_count;
    uint16_t extended_squitter_count;
    uint16_t mode_s_only_count;
    float peak_range_nm; /**< Maximum accepted range since boot or receiver reference change. */
    bool peak_range_valid;
} traffic_stats_t;

/**
 * @brief Iterator callback for traffic_iterate. Return false to stop early.
 * @warning Invoked UNDER the table lock — must not call any traffic_* function
 *          and must not block.
 */
typedef bool (*traffic_visit_fn)(const traffic_target_t *target, void *user_ctx);

/* ───────────────────────────────────────────────────────────────────────────
 *  Lifecycle
 * ─────────────────────────────────────────────────────────────────────────── */

/** @brief Fill @p out_cfg with documented defaults (call before overriding). */
void traffic_config_default(traffic_config_t *out_cfg);

/** @brief Allocate + initialize an instance. @param cfg NULL => defaults. */
esp_err_t traffic_init(const traffic_config_t *cfg, traffic_handle_t *out_handle);

/* ───────────────────────────────────────────────────────────────────────────
 *  Write path (single writer: the decode task)
 * ─────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Merge one decoded message into the target keyed by msg->icao.
 */
esp_err_t traffic_ingest(traffic_handle_t handle, const adsb_msg_t *msg);

/** @brief Set the receiver reference for relative geometry.
 *  @param ref NULL or !valid disables relative geometry. */
esp_err_t traffic_set_receiver_ref(traffic_handle_t handle, const receiver_ref_t *ref);

/**
 * @brief Age the table: drop targets unheard past expiry, demote stale fixes.
 * @param now_us            Current time (adsbin_now_us()).
 * @param out_expired_count May be NULL; number of targets removed.
 * @note  Call periodically (e.g. a 1 Hz Core-1 timer); the component starts no
 *        timer of its own.
 */
esp_err_t traffic_age(traffic_handle_t handle, int64_t now_us, uint32_t *out_expired_count);

/* ───────────────────────────────────────────────────────────────────────────
 *  Read path (map and status)
 * ─────────────────────────────────────────────────────────────────────────── */

/** @brief Invoke @p visit once per live target under the lock. */
esp_err_t traffic_iterate(traffic_handle_t handle, traffic_visit_fn visit,
                          void *user_ctx, size_t *out_visited);

/** @brief Current number of live targets. */
size_t traffic_count(traffic_handle_t handle);

/* ───────────────────────────────────────────────────────────────────────────
 *  Diagnostics / maintenance
 * ─────────────────────────────────────────────────────────────────────────── */

/** @brief Copy cumulative counters. */
esp_err_t traffic_get_stats(traffic_handle_t handle, traffic_stats_t *out_stats);

#ifdef __cplusplus
}
#endif
