#include "profile.h"

#include <string.h>

/* LS §2.1. */
static const Profile profiles[] = {
    /* name           id                 word arith sig  index_sum formal_any word_lists machine exec */
    { "portable-45", "portable-45@0.1", 45,  36,   0,   true,     true,      true,      false,  true  },
    { "m220",        "m220@0.1",        45,  36,   5,   false,    false,     false,     true,   false },
    { "besm6",       "besm6@0.1",       48,  40,   6,   true,     true,      false,     true,   false },
    { "minsk22",     "minsk22@0.1",     36,  36,   6,   true,     true,      true,      true,   false },
};

const Profile *profile_find(const char *name) {
    for (size_t i = 0; i < sizeof profiles / sizeof profiles[0]; i++)
        if (strcmp(profiles[i].name, name) == 0) return &profiles[i];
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
