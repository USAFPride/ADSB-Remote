/**
 * @file    adsbin_err.c
 * @brief   Implementation of adsbin_err_to_str() — the one .c in `common`.
 *
 * @copyright Novabox / ADSBin. Receive-only, experimental, non-certified.
 */

#include "adsbin_err.h"

const char *adsbin_err_to_str(adsbin_err_t e)
{
    // ADSBin-private range first; anything else defers to the IDF table so a
    // wrapped IDF error (e.g. ESP_ERR_TIMEOUT) still prints meaningfully.
    switch (e) {
        case ADSBIN_ERR_NO_DONGLE:     return "ADSBIN_ERR_NO_DONGLE";
        case ADSBIN_ERR_USB_STALL:     return "ADSBIN_ERR_USB_STALL";
        default:                       return esp_err_to_name(e);
    }
}
