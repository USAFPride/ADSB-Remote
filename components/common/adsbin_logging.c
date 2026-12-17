#include "adsbin_logging.h"
#include <stdatomic.h>
#include <string.h>

/* One writer on the management task. Diagnostics take one snapshot per window.
 * Never enable global SDK debug output or persist troubleshooting settings. */
static _Atomic adsbin_log_mode_t mode = ADSBIN_LOG_NORMAL;
static const char *const names[] = {
    [ADSBIN_LOG_NORMAL] = "Normal",
    [ADSBIN_LOG_DETAILED] = "Detailed",
    [ADSBIN_LOG_DEBUG] = "Debug",
};

adsbin_log_mode_t adsbin_log_mode(void)
{
    return atomic_load_explicit(&mode, memory_order_relaxed);
}

const char *adsbin_log_name(void)
{
    return names[adsbin_log_mode()];
}

bool adsbin_log_select(const char *name)
{
    if (!name) return false;
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        if (strcmp(name, names[i]) == 0) {
            atomic_store_explicit(&mode, (adsbin_log_mode_t)i, memory_order_relaxed);
            return true;
        }
    }
    return false;
}
