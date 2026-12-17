#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

/* Management requests use flat JSON objects and C strings. Bound nesting
 * before cJSON recurses and reject both raw and decoded string terminators. */
static inline bool web_flat_body(const char *body, size_t len)
{
    bool quoted = false, object = false;
    if (memchr(body, 0, len)) return false;
    for (size_t i = 0; i < len; ++i) {
        char ch = body[i];
        if (quoted && ch == '\\') {
            if (++i == len) return false;
            if (len - i >= 5 && memcmp(body + i, "u0000", 5) == 0) return false;
        } else if (ch == '"') {
            quoted = !quoted;
        } else if (!quoted) {
            if (ch == '[' || (ch == '{' && object)) return false;
            if (ch == '{') object = true;
        }
    }
    return object && !quoted;
}
