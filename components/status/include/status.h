/**
 * @file    status.h
 * @brief Internal die-temperature monitoring.
 * @copyright Novabox / ADSBin. Receive-only, experimental, non-certified.
 */
#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t status_init(void);

/**
 * @brief Read the most recent die temperature sample.
 * @param out_celsius  Non-NULL; receives the latest temperature in °C.
 * @return ESP_OK; ESP_ERR_INVALID_STATE if no sample yet; ESP_ERR_INVALID_ARG.
 */
esp_err_t status_get_temperature(float *out_celsius);

/**
 * @brief Peak die temperature observed since boot (for §7 thermal field test).
 * @return Worst-case temperature in °C (or NAN if never sampled).
 */
float status_get_peak_temperature(void);

#ifdef __cplusplus
}
#endif
