#ifndef EPSILON_FEATURE_H
#define EPSILON_FEATURE_H

#include <stdbool.h>
#include <stddef.h>

#include "util.h"
#include "diag.h"
#include "header.h"
#include "profile.h"

typedef enum { FK_EXTENSION, FK_SERVICE, FK_LIBRARY } FeatureKind;
typedef struct { const char *name; unsigned version; FeatureKind kind; } Feature;
extern const Feature feature_table[]; extern const size_t feature_count;

typedef struct { Id machine; bool has_machine; Id *needs; size_t nneeds; } Selection;   /* from the command line; locs are zero */
typedef struct {
    const char *language; unsigned language_version;      /* "Эпсилон", 1972 */
    const Profile *machine; bool machine_default;
    bool has_backend;                                     /* set by translate(), not by config_resolve */
    const Feature **features; size_t nfeatures;           /* in the order first named: header, then command line */
    const char *library_name; unsigned library_version; bool is_library;   /* from a библиотека entry */
} Config;

bool config_has(const Config *, const char *name);

/* "name-version", in the arena. */
const char *feature_id(Arena *, const Feature *);

/* Merges the header and the command line (docs/program-header.md, "Resolution",
   "Command line"). An error at a command-line id is at (SrcLoc){0}. Fails through diag_fail. */
Config config_resolve(Arena *, Diag *, const Header *, const Selection *,
                      const Feature *table, size_t ntable);

/* A библиотека entry must name the file at path: its base name without ".eps".
   Fails with E_LIBRARY at the id otherwise; nothing to check without the entry. */
void library_entry_check(Diag *, const Header *, const char *path);

#endif
