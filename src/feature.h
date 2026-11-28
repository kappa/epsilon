#ifndef EPSILON_FEATURE_H
#define EPSILON_FEATURE_H

#include <stdbool.h>
#include <stddef.h>

#include "util.h"
#include "diag.h"
#include "header.h"
#include "library.h"
#include "machine.h"

typedef enum { FK_EXTENSION, FK_SERVICE } FeatureKind;
typedef struct { const char *name; unsigned version; FeatureKind kind; } Feature;
extern const Feature feature_table[]; extern const size_t feature_count;

typedef struct { Id machine; bool has_machine; Id *needs; size_t nneeds;      /* from the command line; locs are zero */
                 LibPath libs; } Selection;
typedef struct { const char *name; bool has_version; unsigned version;   /* version: from its библиотека entry */
                 const char *path; uint32_t file;                 /* index in Diag.files */
                 const char *needed_by;                           /* NULL if the program named it */
                 const Feature **features; size_t nfeatures;      /* built-in features this file selected */
                 const Token *body; size_t nbody;                 /* strictly between its начало and final конец */
                 SrcLoc end; } Needed;                            /* that final конец */
typedef struct {
    const char *language; unsigned language_version;      /* "Эпсилон", 1972 */
    const Machine *machine; bool machine_default;
    bool has_backend;                                     /* set by translate(), not by config_resolve */
    const Feature **features; size_t nfeatures;           /* in the order first named: header, then command line */
    Needed *needed; size_t nneeded;                       /* in splice order: dependencies first */
} Config;

bool features_have(const Feature *const *, size_t n, const char *name);
bool config_has(const Config *, const char *name);
bool config_file_has(const Config *, uint32_t file, const char *name);   /* whether that file's own header selects the feature; 0 = the main file */

/* "name-version", in the arena. */
const char *feature_id(Arena *, const Feature *);

/* Merges the header and the command line (docs/program-header.md, "Resolution",
   "Command line"). A name not in the table is a file found through s->libs, loaded
   with the files it needs (docs/program-header.md, "Needing a file") into Config.needed.
   An error at a command-line id is at (SrcLoc){0}. Fails through diag_fail. */
Config config_resolve(Arena *, Diag *, const Header *, const Selection *,
                      const Feature *table, size_t ntable);

/* A библиотека entry must name the file at path: its base name without ".eps".
   Fails with E_LIBRARY at the id otherwise; nothing to check without the entry. */
void library_entry_check(Arena *, Diag *, const Header *, const char *path);

#endif
