#ifndef EPSILON_PROFILE_H
#define EPSILON_PROFILE_H

#include <stdbool.h>
#include <stddef.h>

#include "util.h"

typedef struct {
    const char *name, *id;                       /* "ФЭСМ", "ФЭСМ-1" */
    unsigned version, word_bits, arith_bits, sig_chars;   /* sig_chars 0 = whole name */
    bool index_sum, formal_any_kind, word_lists, machine_commands, executable;
} Profile;

const Profile *profile_find(const char *name);   /* exact bytes; NULL if unknown */
extern const Profile profile_table[];
extern const size_t profile_count;

/* First sig_chars code points of a valid UTF-8 name, NUL-terminated, in the arena. */
const char *name_key(Arena *, const Profile *, const char *utf8, size_t len);

#endif
