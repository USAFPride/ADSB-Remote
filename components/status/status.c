/**
 * @file    status.c
 * @brief Internal die-temperature watchdog.
 * @copyright Novabox / ADSBin. Receive-only, experimental, non-certified.
 */

#include "status.h"
#include <stdbool.h>
#include <math.h>          // NAN, isnan()

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"          // task creation/pinning + portMUX critical sections

#include "driver/temperature_sensor.h"  // ESP32-P4 internal die temp sensor
#include "esp_log.h"                // diagnostics

#include "adsbin_types.h"           // ADSBIN_CORE_* affinity, adsbin_now_us()

/* ───────────────────────────────────────────────────────────────────────────
 *  Local constants & tunables
 * ─────────────────────────────────────────────────────────────────────────── */

/** @brief Log tag for this component. */
static const char *TAG = "status";
#define STATUS_TASK_STACK                3072
#define STATUS_TASK_PRIO                 1
#define STATUS_DEFAULT_WARN_C            80.0f
#define STATUS_DEFAULT_CRIT_C           95.0f
#define STATUS_DEFAULT_SAMPLE_MS         1000u

/*
 * Hysteresis below the critical threshold for clearing an OVERTEMP condition.
 */
#define STATUS_OVERTEMP_HYST_C           3.0f

/*
 * Bounds for the internal temperature sensor's measurement range. The ESP32-P4
 * sensor calibrates ONE range bracket at install time, and the driver requires
 * the requested [min,max] to fit ENTIRELY INSIDE a single predefined bracket
 * (temperature_sensor.c: range_min >= bracket.min && range_max <= bracket.max).
 *
 * The P4's predefined brackets (esp_hal_ana_conv/esp32p4/temperature_sensor_periph.c)
 * are, by [min,max]: [50,125] [20,100] [-10,80] [-30,50] [-40,20]. A span must sit
 * within ONE of these — it is NOT enough to merely overlap the union. The old
 * 0..100 window straddled the [-10,80] and [20,100] brackets (0 < 20 and 100 > 80),
 * so it fit NEITHER and tripped temperature_sensor_choose_best_range() ->
 * "Out of testing range", disabling the watchdog every boot.
 *
 * 20..100 fits the [20,100] bracket exactly. A fanless ESP32-P4 box idles well
 * above 20 °C and we only ever care about the WARN/CRIT (80/95 °C) end, so the
 * 20 °C floor costs us nothing the thermal logic uses, while 100 °C comfortably
 * covers the hottest the die realistically reaches.
 */
#define STATUS_TSENS_RANGE_MIN_C         (20)
#define STATUS_TSENS_RANGE_MAX_C         (100)
static bool s_initialized = false;
static temperature_sensor_handle_t s_tsens = NULL;
/* ── Temperature sample state (guarded by s_temp_lock) ──────────────────────── */

/**
 * @brief Spinlock guarding the temperature sample snapshot.
 *
 * A portMUX, not a mutex: status_get_temperature() / status_get_peak_temperature()
 * may be polled from anywhere and must never block. The critical sections are a
 * couple of float copies — microscopic.
 */
static portMUX_TYPE s_temp_lock = portMUX_INITIALIZER_UNLOCKED;

/** @brief Most recent die-temperature reading, °C. NAN until first sample.      */
static float s_temp_latest_c = NAN;

/** @brief Worst-case (peak) die temperature since boot, °C. NAN until sampled.  */
static float s_temp_peak_c = NAN;

/** @brief True once at least one valid temperature sample has landed.           */
static bool  s_temp_have_sample = false;

/**
 * @brief Latched over-temperature state for hysteresis.
 *
 * Owned by the status task.
 */
static bool s_overtemp_latched = false;

static void status_temp_sample(void)
{
    if (s_tsens == NULL) {
        return;
    }

    // Read the die temperature. A transient driver error just skips this sample;
    // the previous value (and peak) stand, and we try again next period.
    float celsius = NAN;
    esp_err_t err = temperature_sensor_get_celsius(s_tsens, &celsius);
    if (err != ESP_OK || isnan(celsius)) {
        ESP_LOGW(TAG, "temperature read failed: %s", esp_err_to_name(err));
        return;
    }

    // Publish latest + update the running peak under the spinlock. Both are tiny
    // float writes, so the critical section is a handful of cycles.
    taskENTER_CRITICAL(&s_temp_lock);
    s_temp_latest_c   = celsius;
    s_temp_have_sample = true;
    if (isnan(s_temp_peak_c) || celsius > s_temp_peak_c) {
        s_temp_peak_c = celsius;
    }
    taskEXIT_CRITICAL(&s_temp_lock);

    /* ── Hysteretic over-temperature escalation ──────────────────────────────
     * Trip at/above crit; clear only after dropping a few degrees back under it.
     */
    if (!s_overtemp_latched && celsius >= STATUS_DEFAULT_CRIT_C) {
        s_overtemp_latched = true;
        ESP_LOGW(TAG, "OVERTEMP: die %.1f C >= crit %.1f C",
                 celsius, STATUS_DEFAULT_CRIT_C);
    } else if (s_overtemp_latched &&
               celsius <= (STATUS_DEFAULT_CRIT_C - STATUS_OVERTEMP_HYST_C)) {
        s_overtemp_latched = false;
        ESP_LOGI(TAG, "OVERTEMP cleared: die %.1f C", celsius);
    } else if (celsius >= STATUS_DEFAULT_WARN_C && !s_overtemp_latched) {
        ESP_LOGW(TAG, "temp warn: die %.1f C (warn %.1f, crit %.1f)",
                 celsius, STATUS_DEFAULT_WARN_C, STATUS_DEFAULT_CRIT_C);
    }
}

static void status_task(void *arg)
{
    (void)arg;
    TickType_t next_wake = xTaskGetTickCount();
    for (;;) {
        status_temp_sample();
        vTaskDelayUntil(&next_wake, pdMS_TO_TICKS(STATUS_DEFAULT_SAMPLE_MS));
    }
}

/**
 * @brief Install and enable the ESP32-P4 internal temperature sensor.
 *
 * @return ESP_OK on success; esp_err_t from the driver on failure (in which case
 *         s_tsens stays NULL and temperature sampling is skipped by the task).
 */
static esp_err_t status_temp_sensor_start(void)
{
    // Configure the measurement window. The DEFAULT macro picks the best internal
    // range/offset for the requested min/max bracket.
    temperature_sensor_config_t cfg =
        TEMPERATURE_SENSOR_CONFIG_DEFAULT(STATUS_TSENS_RANGE_MIN_C,
                                          STATUS_TSENS_RANGE_MAX_C);

    esp_err_t err = temperature_sensor_install(&cfg, &s_tsens);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "temperature_sensor_install failed: %s",
                 esp_err_to_name(err));
        s_tsens = NULL;
        return err;
    }

    // Power the sensor up so reads return live data.
    err = temperature_sensor_enable(s_tsens);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "temperature_sensor_enable failed: %s",
                 esp_err_to_name(err));
        // Roll back the install so we leave no half-initialised handle behind.
        temperature_sensor_uninstall(s_tsens);
        s_tsens = NULL;
        return err;
    }

    return ESP_OK;
}

/* ───────────────────────────────────────────────────────────────────────────
 *  Lifecycle
 * ─────────────────────────────────────────────────────────────────────────── */

esp_err_t status_init(void)
{
    if (s_initialized) {
        return ESP_OK;
    }
    esp_err_t err = status_temp_sensor_start();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "temperature watchdog disabled (sensor init failed)");
    }
    BaseType_t ok = xTaskCreatePinnedToCore(
        &status_task,            // entry point
        "status",                // task name (shows up in `top` / traces)
        STATUS_TASK_STACK,       // stack size in bytes
        NULL,                    // no per-task argument
        STATUS_TASK_PRIO,        // just above idle — lowest-stakes work in the box
        NULL,
        ADSBIN_CORE_DECODE);     // Core 1 (housekeeping)
    if (ok != pdPASS) {
        ESP_LOGE(TAG, "xTaskCreatePinnedToCore(status) failed");
        if (s_tsens != NULL) {
            temperature_sensor_disable(s_tsens);
            temperature_sensor_uninstall(s_tsens);
            s_tsens = NULL;
        }
        return ESP_ERR_NO_MEM;
    }

    s_initialized = true;
    ESP_LOGI(TAG,
             "status up: warn=%.1fC crit=%.1fC sample=%ums",
             STATUS_DEFAULT_WARN_C, STATUS_DEFAULT_CRIT_C, (unsigned)STATUS_DEFAULT_SAMPLE_MS);

    return ESP_OK;
}

esp_err_t status_get_temperature(float *out_celsius)
{
    if (out_celsius == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    // Coherent copy-out under the spinlock. If nothing has sampled yet, report
    // INVALID_STATE so the caller can distinguish "no data" from "0 °C".
    taskENTER_CRITICAL(&s_temp_lock);
    bool  have = s_temp_have_sample;
    float val  = s_temp_latest_c;
    taskEXIT_CRITICAL(&s_temp_lock);

    if (!have) {
        return ESP_ERR_INVALID_STATE;
    }

    *out_celsius = val;
    return ESP_OK;
}

float status_get_peak_temperature(void)
{
    // Single coherent float read. Returns NAN if never sampled (header contract),
    // which callers test with isnan().
    taskENTER_CRITICAL(&s_temp_lock);
    float peak = s_temp_peak_c;
    taskEXIT_CRITICAL(&s_temp_lock);

    return peak;
}
