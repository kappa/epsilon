/* POSIX reserves this name for the application to define, before any header. */
/* NOLINTNEXTLINE(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp) */
#define _POSIX_C_SOURCE 200809L

#include "library.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "translate.h"

const char *const library_exts[2] = { ".eps", ".эпс" };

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

/* The entry of dir named exactly name + ext: its path if it is a regular file, else NULL
   with *odd set to the path. On no such entry, *hint may be set to a name that differs in case. */
static const char *find_in(Arena *a, const char *dirname, const char *name, const char *ext, const char **hint, const char **odd) {
    DIR *dir = opendir(dirname);
    if (!dir) return NULL;
    size_t nlen = strlen(name), elen = strlen(ext);
    char *want = arena_alloc(a, nlen + elen + 1);
    memcpy(want, name, nlen);
    memcpy(want + nlen, ext, elen + 1);
    char *found = NULL;
    for (const struct dirent *e; (e = readdir(dir)) != NULL;) {
        size_t len = strlen(e->d_name);
        if (strcmp(e->d_name, want) == 0) {
            size_t dlen = strlen(dirname);
            found = arena_alloc(a, dlen + 1 + len + 1);
            memcpy(found, dirname, dlen);
            found[dlen] = '/';
            memcpy(found + dlen + 1, e->d_name, len + 1);
            struct stat st;
            if (stat(found, &st) != 0 || !S_ISREG(st.st_mode)) {
                if (!*odd) *odd = found;
                found = NULL;
            }
            break;
        }
        /* The extension is compared exactly, the base name after case folding. */
        if (!*hint && len > elen && strcmp(e->d_name + len - elen, ext) == 0 && name_fold_equal(e->d_name, want))
            *hint = arena_strndup(a, e->d_name, len - elen);
    }
    closedir(dir);
    return found;
}

const char *library_find(Arena *a, const LibPath *p, const char *name, const char **hint, const char **odd) {
    *hint = NULL;
    *odd = NULL;
    if (!*name) return NULL;
    for (size_t i = 0; i < p->ndirs; i++)
        for (size_t x = 0; x < sizeof library_exts / sizeof *library_exts; x++) {
            const char *found = find_in(a, p->dirs[i], name, library_exts[x], hint, odd);
            if (!found) continue;
            *hint = *odd = NULL;
            return found;
        }
    return NULL;
}

static const char *reason(Arena *a, const char *what, int err) {
    const char *text = strerror(err);
    size_t n = strlen(what) + 2 + strlen(text) + 1;
    char *r = arena_alloc(a, n);
    snprintf(r, n, "%s: %s", what, text);
    return r;
}

char *source_read(Arena *a, const char *path, size_t *n, const char **why) {
    *n = 0;
    *why = NULL;
    errno = 0;
    FILE *f = fopen(path, "rb");
    if (!f) {
        *why = errno ? reason(a, "cannot open", errno) : "cannot open";
        return NULL;
    }
    size_t cap = 65536, len = 0, limit = (size_t)TRANSLATE_SOURCE_MAX + 1;
    char *buf = malloc(cap);
    if (!buf) *why = "out of host memory";
    errno = 0;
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
    if (!*why && ferror(f)) *why = errno ? reason(a, "cannot read", errno) : "cannot read";
    fclose(f);
    char *s = *why ? NULL : arena_strndup(a, buf, len);
    free(buf);
    if (s) *n = len;
    return s;
}

char *library_read(Arena *a, const char *path, size_t *n, const char **why) {
    char *s = source_read(a, path, n, why);
    if (s && *n > (size_t)TRANSLATE_SOURCE_MAX) {
        *n = 0;
        *why = "larger than the source size limit";
        return NULL;
    }
    return s;
}

bool file_key(const char *path, FileKey *k) {
    struct stat st;
    if (stat(path, &st) != 0) return false;
    *k = (FileKey){ (uint64_t)st.st_dev, (uint64_t)st.st_ino };
    return true;
}
