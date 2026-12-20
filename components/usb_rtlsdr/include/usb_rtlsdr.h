/**
 * @file    usb_rtlsdr.h
 * @brief   RTL-SDR USB-HS host driver — public contract.
 *
 * @details
 *   Enumerates an RTL2832U + R820T2 dongle on the ESP32-P4's USB 2.0 High-Speed
 *   host port, configures the tuner for 1090ES (2 MS/s, fixed max gain), and
 *   streams continuous bulk-IN IQ into an internally-owned no-split ring buffer.
 *
 *   HANDOFF MODEL: this driver OWNS the IQ ring. The USB
 *   completion path (Core 0) writes ::iq_block_t-described chunks into it;
 *   `demod1090` pulls from the same ring (also Core 0). `main` fetches the ring
 *   via usb_rtlsdr_get_iq_ring() and passes it to demod1090_start(). There is no
 *   per-block copy callback on the hot path — the ring IS the seam.
 *
 *   Each received ring item is an ::iq_block_t whose @c samples points at the
 *   bytes that immediately follow it in the same ring allocation; the consumer
 *   must release the item (vRingbufferReturnItem) after processing and must not
 *   retain @c samples (see the borrow rule in adsbin_types.h).
 *
 * @par Core affinity
 *   Core 0 (::ADSBIN_CORE_DSP). The USB host task + bulk-IN completions run
 *   pinned here so nothing competes with the ~4 MB/s ingest. get_* are
 *   internally serialized and safe to call from Core 1 while streaming.
 *
 * @copyright Novabox / ADSBin. Receive-only, experimental, non-certified.
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/ringbuf.h"
#include "adsbin_types.h"   /* iq_block_t, ADSB_SAMPLE_RATE_HZ, ADSB_CENTER_FREQ_HZ */

#ifdef __cplusplus
extern "C" {
#endif

/* ───────────────────────────────────────────────────────────────────────────
 *  Owned enums / types
 * ─────────────────────────────────────────────────────────────────────────── */

/** @brief Tuner gain mode. Default is fixed/manual with AGC off. */
typedef enum {
    USB_RTLSDR_GAIN_MANUAL_FIXED = 0, /**< Fixed gain, tuner+RTL AGC off (ADS-B). */
    USB_RTLSDR_GAIN_HW_AGC       = 1, /**< Hardware AGC on (noisy installs only). */
} usb_rtlsdr_gain_mode_t;

/** @brief Driver lifecycle / liveness state. */
typedef enum {
    USB_RTLSDR_STATE_UNINIT = 0,
    USB_RTLSDR_STATE_NO_DEVICE,   /**< Host up, no dongle enumerated.            */
    USB_RTLSDR_STATE_OPEN_IDLE,   /**< Device open, not streaming.               */
    USB_RTLSDR_STATE_STREAMING,   /**< Bulk-IN flowing.                          */
    USB_RTLSDR_STATE_RECOVERING,  /**< Stall/error; re-enumerating.   */
    USB_RTLSDR_STATE_FAULT,       /**< Unrecoverable.                            */
} usb_rtlsdr_state_t;

/** @brief One-time install config (usb_rtlsdr_init). Zeroed fields take defaults. */
typedef struct {
    size_t ring_capacity_blocks;  /**< IQ ring depth in blocks (0 => default 16). */
    size_t block_size_iq_pairs;   /**< IQ pairs per delivered block (0 => default).*/
    int    usb_task_priority;     /**< USB host task priority (0 => default).     */
    int    usb_task_core_id;      /**< Core to pin to (default ADSBIN_CORE_DSP).  */
    bool   auto_recover;          /**< Re-enumerate on stall/disconnect.    */
} usb_rtlsdr_config_t;

/** @brief Per-stream tuner config (usb_rtlsdr_start). Defaults target 1090ES. */
typedef struct {
    usb_rtlsdr_gain_mode_t gain_mode;           /**< Default MANUAL_FIXED.        */
    int                    gain_tenth_db;       /**< Default 496 (49.6 dB).       */
    int                    freq_correction_ppm; /**< Default 0.       */
    bool                   bias_tee_enable;     /**< Default false (S8 LNA opt-in).*/
} usb_rtlsdr_stream_config_t;

/** @brief Liveness snapshot (usb_rtlsdr_get_status). */
typedef struct {
    usb_rtlsdr_state_t state;
    bool               device_present;
    bool               streaming;
    esp_err_t          last_error;     /**< Last non-fatal error, ESP_OK if none. */
    int64_t            last_block_us;  /**< adsbin_now_us() of latest block (0=n/a).*/
    uint32_t configured_freq_hz; /**< Requested center frequency. */
    uint32_t pll_lo_hz;          /**< Last programmed LO, zero if unknown. */
    bool pll_lock_known;        /**< Last tune returned a readable lock bit. */
    bool pll_locked;            /**< Last observed lock bit, not live polling. */
} usb_rtlsdr_status_t;

/** @brief Throughput / health counters (usb_rtlsdr_get_stats). */
typedef struct {
    uint64_t total_bytes;     /**< Cumulative IQ bytes delivered.                */
    uint64_t total_blocks;    /**< Cumulative blocks delivered.                  */
    uint64_t overflow_drops;  /**< Blocks dropped (ring full).                   */
    uint32_t usb_stall_count; /**< Bulk endpoint stalls.                         */
    uint32_t reset_count;     /**< Re-enumeration/reset events.                  */
    uint32_t measured_sps;    /**< Most recent measured effective sample rate.   */
    uint8_t  iq_min_i;        /**< Min I of latest periodic sampled USB transfer. */
    uint8_t  iq_max_i;        /**< Max I of latest periodic sampled USB transfer. */
    uint8_t  iq_min_q;        /**< Min Q of latest periodic sampled USB transfer. */
    uint8_t  iq_max_q;        /**< Max Q of latest periodic sampled USB transfer. */
    uint32_t iq_sample_pairs; /**< Pairs inspected in latest sampled transfer.    */

    /* Instrumentation-only USB bulk-IN diagnostics (cumulative counters).
     * These do not change transfer sizes, RF tuning, or IQ handling. */
    uint64_t urb_completions;       /**< Completed bulk-IN transfers. */
    uint64_t urb_input_bytes;       /**< Bytes received before any ring drops. */
    uint64_t urb_short_transfers;   /**< Completed transfers shorter than requested. */
    uint64_t urb_gap_count;         /**< Valid successive completion intervals. */
    uint64_t urb_gap_sum_us;        /**< Sum of callback-entry-to-entry gaps (us). */
    uint32_t urb_gap_max_us;        /**< Maximum valid gap since counters reset. */
    uint64_t urb_gap_over_12ms;     /**< Valid gaps longer than 12 ms. */
    uint64_t urb_gap_over_100ms;    /**< Discontinuities excluded from averages. */
    uint64_t urb_prestats_samples;  /**< 1-in-16 measurements of callback work. */
    uint64_t urb_prestats_sum_us;   /**< Sum of sampled pre-stats processing (us). */
    uint32_t urb_prestats_max_us;   /**< Peak sampled pre-stats processing (us). */
    uint64_t urb_submit_failures;  /**< Failed bulk-IN re-submissions. */
} usb_rtlsdr_stats_t;

/* ───────────────────────────────────────────────────────────────────────────
 *  Lifecycle
 * ─────────────────────────────────────────────────────────────────────────── */

/** @brief Install the USB-HS host stack + driver and allocate the IQ ring.
 *  Does not start streaming. @param cfg NULL => all defaults. */
esp_err_t usb_rtlsdr_init(const usb_rtlsdr_config_t *cfg);

/** @brief Stop streaming, release transfers, close device, uninstall host stack. */
esp_err_t usb_rtlsdr_deinit(void);

/** @brief Open the dongle, apply @p stream_cfg, begin continuous bulk-IN.
 *  Idempotent if already streaming the same config. @param stream_cfg NULL => defaults.
 *  Latches streaming intent for later enumeration. */
esp_err_t usb_rtlsdr_start(const usb_rtlsdr_stream_config_t *stream_cfg);

/** @brief Get the IQ ring this driver produces into; main hands it to demod1090.
 *  @return Ring handle (valid after init), or NULL if uninitialized. */
RingbufHandle_t usb_rtlsdr_get_iq_ring(void);


/** @brief Whether the driver has adopted a receiver (0 or 1). */
int usb_rtlsdr_active_count(void);
/* ───────────────────────────────────────────────────────────────────────────
 *  Health / stats
 * ─────────────────────────────────────────────────────────────────────────── */

esp_err_t usb_rtlsdr_get_status(usb_rtlsdr_status_t *out_status);      /**< Liveness snapshot.    */
esp_err_t usb_rtlsdr_get_stats(usb_rtlsdr_stats_t *out_stats);        /**< Throughput counters.  */
#ifdef __cplusplus
}
#endif
