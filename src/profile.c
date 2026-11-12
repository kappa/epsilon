#include "profile.h"

#include <string.h>

static const Command fesm_commands[] = {
    /* op a1    a2     a3 */
    { 1, true, false, true },
};

/* LS §2.1. */
const Profile profile_table[] = {
    /* name      id           ver word arith sig  index_sum formal_any word_lists commands */
    { "ФЭСМ",    "ФЭСМ-2",    2,  45,  36,   0,   true,     true,      true,      { CS_DEFINED, fesm_commands, sizeof fesm_commands / sizeof fesm_commands[0] } },
    { "М220",    "М220-1",    1,  45,  36,   5,   false,    false,     false,     { CS_OPAQUE, NULL, 0 } },
    { "БЭСМ6",   "БЭСМ6-1",   1,  48,  40,   6,   true,     true,      false,     { CS_OPAQUE, NULL, 0 } },
    { "Минск22", "Минск22-1", 1,  36,  36,   6,   true,     true,      true,      { CS_OPAQUE, NULL, 0 } },
};
const size_t profile_count = sizeof profile_table / sizeof profile_table[0];

const Profile *profile_find(const char *name) {
    for (size_t i = 0; i < profile_count; i++)
        if (strcmp(profile_table[i].name, name) == 0) return &profile_table[i];
    return NULL;
}

const Command *command_find(const Profile *p, unsigned op) {
    if (p->commands.kind != CS_DEFINED) return NULL;
    for (size_t i = 0; i < p->commands.ncmds; i++)
        if (p->commands.cmds[i].op == op) return &p->commands.cmds[i];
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
