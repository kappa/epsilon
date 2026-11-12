#ifndef EPSILON_PROFILE_H
#define EPSILON_PROFILE_H

#include <stdbool.h>
#include <stddef.h>

#include "util.h"

typedef enum { CS_NONE, CS_OPAQUE, CS_DEFINED } CommandSetKind;
typedef struct { unsigned op; bool a1, a2, a3; } Command;      /* which fields the command uses */
typedef struct { CommandSetKind kind; const Command *cmds; size_t ncmds; } CommandSet;

typedef struct {
    const char *name, *id;                       /* "ФЭСМ", "ФЭСМ-2" */
    unsigned version, word_bits, arith_bits, sig_chars;   /* sig_chars 0 = whole name */
    bool index_sum, formal_any_kind, word_lists;
    CommandSet commands;
} Profile;

const Profile *profile_find(const char *name);   /* exact bytes; NULL if unknown */
const Command *command_find(const Profile *, unsigned op);     /* NULL unless the set is defined and has op */
extern const Profile profile_table[];
extern const size_t profile_count;

/* First sig_chars code points of a valid UTF-8 name, NUL-terminated, in the arena. */
const char *name_key(Arena *, const Profile *, const char *utf8, size_t len);

#endif
