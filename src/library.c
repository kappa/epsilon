/* POSIX reserves this name for the application to define, before any header. */
/* NOLINTNEXTLINE(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp) */
#define _POSIX_C_SOURCE 200809L

#include "library.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "translate.h"

static const char EXT[] = ".eps";

LibPath libpath_build(Arena *a, const char **flag_dirs, size_t nflags, const char *env, const char *dflt) {
    size_t cap = nflags + (dflt != NULL);
    for (const char *s = env; s && *s; s++) cap += *s == ':';
    if (env) cap++;
    LibPath p = { arena_alloc(a, (cap ? cap : 1) * sizeof *p.dirs), 0 };
    for (size_t i = 0; i < nflags; i++) p.dirs[p.ndirs++] = flag_dirs[i];
    for (const char *s = env; s && *s;) {
        size_t len = strcspn(s, ":");
        if (len) p.dirs[p.ndirs++] = arena_strndup(a, s, len);
        s += len + (s[len] == ':');
    }
    if (dflt) p.dirs[p.ndirs++] = dflt;
    return p;
}

const char *library_find(Arena *a, const LibPath *p, const char *name, const char **hint) {
    size_t nlen = strlen(name), elen = sizeof EXT - 1;
    char *want = arena_alloc(a, nlen + elen + 1);
    memcpy(want, name, nlen);
    memcpy(want + nlen, EXT, elen + 1);
    *hint = NULL;
    for (size_t i = 0; i < p->ndirs; i++) {
        DIR *dir = opendir(p->dirs[i]);
        if (!dir) continue;
        const char *found = NULL;
        for (const struct dirent *e; !found && (e = readdir(dir)) != NULL;) {
            size_t len = strlen(e->d_name);
            if (strcmp(e->d_name, want) == 0) {
                size_t dlen = strlen(p->dirs[i]);
                char *path = arena_alloc(a, dlen + 1 + len + 1);
                memcpy(path, p->dirs[i], dlen);
                path[dlen] = '/';
                memcpy(path + dlen + 1, e->d_name, len + 1);
                found = path;
            } else if (!*hint && len > elen && strcmp(e->d_name + len - elen, EXT) == 0) {
                char *base = arena_strndup(a, e->d_name, len - elen);
                if (name_fold_equal(base, name)) *hint = base;
            }
        }
        closedir(dir);
        if (found) {
            *hint = NULL;
            return found;
        }
    }
    return NULL;
}

char *library_read(Arena *a, const char *path, size_t *n, const char **why) {
    *n = 0;
    *why = NULL;
    FILE *f = fopen(path, "rb");
    if (!f) {
        *why = "cannot open";
        return NULL;
    }
    size_t cap = 65536, len = 0, limit = (size_t)TRANSLATE_SOURCE_MAX + 1;
    char *buf = malloc(cap);
    if (!buf) *why = "out of host memory";
    while (!*why && len < limit) {
        if (len == cap) {
            cap = cap * 2 < limit ? cap * 2 : limit;
            char *grown = realloc(buf, cap);
            if (!grown) { *why = "out of host memory"; break; }
            buf = grown;
        }
        /* cppcheck-suppress [pointerOutOfBoundsCond, nullPointerArithmeticOutOfMemory] -- the loop is not
           entered when malloc fails, and len < cap here */
        size_t want = cap - len, got = fread(buf + len, 1, want, f);
        len += got;
        if (got < want) break;
    }
    if (!*why && ferror(f)) *why = "read error";
    if (!*why && len > (size_t)TRANSLATE_SOURCE_MAX) *why = "larger than the source size limit";
    fclose(f);
    char *s = *why ? NULL : arena_strndup(a, buf, len);
    free(buf);
    if (s) *n = len;
    return s;
}
