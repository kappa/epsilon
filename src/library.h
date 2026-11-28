#ifndef EPSILON_LIBRARY_H
#define EPSILON_LIBRARY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "util.h"

typedef struct { const char **dirs; size_t ndirs; } LibPath;     /* in search order */
/* Appends, in this order: each flag dir, each non-empty entry of env (colon-separated, may be NULL), then dflt
   (may be NULL). */
LibPath libpath_build(Arena *, const char **flag_dirs, size_t nflags, const char *env, const char *dflt);
/* A library file is NAME.eps or NAME.эпс; in one directory .eps is tried first. */
extern const char *const library_exts[2];

/* The path of the first directory entry named exactly NAME.eps or NAME.эпс that is a regular file, or NULL.
   On NULL, *hint is the base name (without its extension) of an entry that equals NAME after case folding,
   or NULL; *odd is the path of the first entry named exactly so that is not a regular file,
   or NULL. */
const char *library_find(Arena *, const LibPath *, const char *name, const char **hint, const char **odd);
/* The file's bytes, NUL-terminated, with *n set; or NULL with *why set to a short reason that carries
   the system's error text. Reads at most TRANSLATE_SOURCE_MAX + 1 bytes and accepts all of them, so
   translate can report an oversized file as E_SOURCE_TOO_BIG. */
char *source_read(Arena *, const char *path, size_t *n, const char **why);
/* As source_read, but a file larger than TRANSLATE_SOURCE_MAX is NULL with a reason. */
char *library_read(Arena *, const char *path, size_t *n, const char **why);
/* A file's identity, whatever path names it: device and inode. */
typedef struct { uint64_t dev, ino; } FileKey;
bool file_key(const char *path, FileKey *);       /* false if the path cannot be examined */
#ifndef EPSILON_LIBDIR
#define EPSILON_LIBDIR "lib"
#endif

#endif
