#include "profile.h"

#include <string.h>

/* LS §2.1. */
const Profile profile_table[] = {
    /* name      id           ver word arith sig  index_sum formal_any word_lists machine exec */
    { "ФЭСМ",    "ФЭСМ-1",    1,  45,  36,   0,   true,     true,      true,      false,  true  },
    { "М220",    "М220-1",    1,  45,  36,   5,   false,    false,     false,     true,   false },
    { "БЭСМ6",   "БЭСМ6-1",   1,  48,  40,   6,   true,     true,      false,     true,   false },
    { "Минск22", "Минск22-1", 1,  36,  36,   6,   true,     true,      true,      true,   false },
};
const size_t profile_count = sizeof profile_table / sizeof profile_table[0];

const Profile *profile_find(const char *name) {
    for (size_t i = 0; i < profile_count; i++)
        if (strcmp(profile_table[i].name, name) == 0) return &profile_table[i];
    return NULL;
}

const char *name_key(Arena *a, const Profile *p, const char *utf8, size_t len) {
    const char *s = utf8, *end = utf8 + len;
    for (unsigned n = 0; s < end && (p->sig_chars == 0 || n < p->sig_chars); n++) {
        uint32_t cp;
        int used = utf8_decode(s, end, &cp);
        s += used ? used : 1;
    }
    return arena_strndup(a, utf8, (size_t)(s - utf8));
}
