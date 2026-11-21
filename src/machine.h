#ifndef EPSILON_MACHINE_H
#define EPSILON_MACHINE_H

#include <stdbool.h>
#include <stddef.h>

#include "util.h"
#include "diag.h"

typedef enum { CS_NONE, CS_OPAQUE, CS_DEFINED } CommandSetKind;
typedef struct { unsigned op; bool a1, a2, a3; } Command;      /* which fields the command uses */
typedef struct { CommandSetKind kind; const Command *cmds; size_t ncmds; } CommandSet;

typedef struct {
    const char *name, *id;                       /* "ФЭСМ", "ФЭСМ-2" */
    unsigned version, word_bits, arith_bits, sig_chars;   /* sig_chars 0 = whole name */
    bool index_sum, formal_any_kind, word_vectors;
    CommandSet commands;
} Machine;

const Machine *machine_find(const char *name);   /* exact bytes; NULL if unknown */
const Command *command_find(const Machine *, unsigned op);     /* NULL unless the set is defined and has op */
extern const Machine machine_table[];
extern const size_t machine_count;

/* A name beginning with 'ь' or 'Ь' (docs/program-header.md, "Private names"). */
bool name_private(const char *utf8);

/* First sig_chars code points of a valid UTF-8 name, NUL-terminated, in the arena.
   For a private name written in a file other than file 0, NAME_MARK and the file
   index follow, so equal spellings in two files give two keys. */
const char *name_key(Arena *, const Machine *, const char *utf8, size_t len, uint32_t file);

/* Bytes of key before its NAME_MARK: the name as written, cut to its significant characters. */
size_t name_shown_len(const char *key);

#endif
