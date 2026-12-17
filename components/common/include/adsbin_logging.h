#pragma once
#include <stdbool.h>

typedef enum {
    ADSBIN_LOG_NORMAL,
    ADSBIN_LOG_DETAILED,
    ADSBIN_LOG_DEBUG
} adsbin_log_mode_t;

adsbin_log_mode_t adsbin_log_mode(void);
const char *adsbin_log_name(void);
bool adsbin_log_select(const char *name);
