#ifndef EPSILON_UTIL_H
#define EPSILON_UTIL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct Arena Arena;

Arena *arena_new(void);
void  *arena_alloc(Arena *, size_t);              /* zeroed; aborts the process on host OOM */
char  *arena_strndup(Arena *, const char *, size_t);
void   arena_free(Arena *);

/* Bytes used by the code point at s; 0 = invalid, truncated, overlong or surrogate. */
int utf8_decode(const char *s, const char *end, uint32_t *cp);
/* Code points in len bytes of valid UTF-8. */
size_t utf8_count(const char *s, size_t len);
/* Writes the UTF-8 encoding of cp to out and returns its length; 0 = not a Unicode scalar value. */
int utf8_encode(uint32_t cp, char out[4]);
/* Equal after folding A–Z, А–Я and Ё to lower case, code point by code point; invalid UTF-8 is unequal. */
bool name_fold_equal(const char *, const char *);

/* Returns storage for at least *cap * 2 elements holding the old *cap elements.
   A NULL arena uses realloc, so the caller frees the data. */
void *vec_grow(Arena *, void *data, size_t *cap, size_t elem_size);

/* vec is any struct { T *data; size_t len, cap; }. The item is variadic so
   compound literals containing commas pass through unbracketed. */
#define VEC_PUSH(arena, vec, ...) do { \
    if ((vec).len == (vec).cap) \
        (vec).data = vec_grow((arena), (vec).data, &(vec).cap, sizeof *(vec).data); \
    (vec).data[(vec).len++] = (__VA_ARGS__); \
} while (0)

/* The most syllables a word or a word of a vector may be declared with: no machine word is wider. */
enum { SYLLABLES_MAX = 48 };

#endif
