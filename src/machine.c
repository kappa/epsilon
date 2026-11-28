#include "machine.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

/* The operation codes here are decimal; a program writes them in octal, so 8 is (10, …). */
static const Command fesm_commands[] = {
    /* op a1    a2     a3 */
    { 1, true, true, true },      /* a character out;  a2: the channel */
    { 2, false, true, true },     /* a character in */
    { 3, true, true, true },      /* a byte out */
    { 4, false, true, true },     /* a byte in */
    { 5, true, true, true },      /* open: a1 the name, a2 the mode */
    { 6, false, true, true },     /* close */
    { 7, true, true, true },      /* move to a1 bytes from the start */
    { 8, false, true, true },     /* tell */
};

/* LS §2.1. */
const Machine machine_table[] = {
    /* name      id           ver word arith sig  commands */
    { "ФЭСМ",    "ФЭСМ-4",    4,  45,  36,   0,   { CS_DEFINED, fesm_commands, sizeof fesm_commands / sizeof fesm_commands[0] } },
    { "М220",    "М220-1",    1,  45,  36,   5,   { CS_OPAQUE, NULL, 0 } },
    { "БЭСМ6",   "БЭСМ6-1",   1,  48,  40,   6,   { CS_OPAQUE, NULL, 0 } },
    { "Минск22", "Минск22-1", 1,  36,  36,   6,   { CS_OPAQUE, NULL, 0 } },
};
const size_t machine_count = sizeof machine_table / sizeof machine_table[0];

const Machine *machine_find(const char *name) {
    for (size_t i = 0; i < machine_count; i++)
        if (strcmp(machine_table[i].name, name) == 0) return &machine_table[i];
    return NULL;
}

const Command *command_find(const Machine *machine, unsigned op) {
    if (machine->commands.kind != CS_DEFINED) return NULL;
    for (size_t i = 0; i < machine->commands.ncmds; i++)
        if (machine->commands.cmds[i].op == op) return &machine->commands.cmds[i];
    return NULL;
}

bool name_private(const char *utf8) { return strncmp(utf8, "ь", 2) == 0 || strncmp(utf8, "Ь", 2) == 0; }

uint32_t name_scope(const Token *t) { return name_private(t->text) ? t->loc.file : 0; }

const char *name_key(Arena *a, const Machine *machine, const char *utf8, size_t len, uint32_t file) {
    const char *s = utf8, *end = utf8 + len;
    for (unsigned n = 0; s < end && (machine->sig_chars == 0 || n < machine->sig_chars); n++) {
        uint32_t cp;
        int used = utf8_decode(s, end, &cp);
        s += used ? used : 1;
    }
    size_t n = (size_t)(s - utf8);
    if (file == 0 || len < 2 || !name_private(utf8)) return arena_strndup(a, utf8, n);
    char *key = arena_alloc(a, n + 12);
    memcpy(key, utf8, n);
    snprintf(key + n, 12, "%c%" PRIu32, NAME_MARK, file);
    return key;
}

size_t name_shown_len(const char *key) {
    const char *mark = strchr(key, NAME_MARK);
    return mark ? (size_t)(mark - key) : strlen(key);
}
