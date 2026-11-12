#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CHUNK_MIN = 64 * 1024 };

typedef struct Chunk {
    struct Chunk *next;
    size_t used, size;
    max_align_t data[];
} Chunk;

struct Arena { Chunk *head; };

static _Noreturn void out_of_memory(void) {
    fputs("epsilon: out of host memory\n", stderr);
    abort();
}

Arena *arena_new(void) {
    Arena *a = calloc(1, sizeof *a);
    if (!a) out_of_memory();
    return a;
}

void *arena_alloc(Arena *a, size_t n) {
    const size_t align = _Alignof(max_align_t);
    if (n > SIZE_MAX - align) out_of_memory();
    n = (n + align - 1) / align * align;
    Chunk *c = a->head;
    if (!c || c->size - c->used < n) {
        size_t size = n > CHUNK_MIN ? n : CHUNK_MIN;
        if (size > SIZE_MAX - sizeof *c) out_of_memory();
        c = calloc(1, sizeof *c + size);
        if (!c) out_of_memory();
        c->size = size;
        c->next = a->head;
        a->head = c;
    }
    void *p = (char *)c->data + c->used;
    c->used += n;
    return p;
}

char *arena_strndup(Arena *a, const char *s, size_t n) {
    if (n == SIZE_MAX) out_of_memory();
    char *p = arena_alloc(a, n + 1);
    memcpy(p, s, n);
    return p;
}

void arena_free(Arena *a) {
    if (!a) return;
    for (Chunk *c = a->head, *next; c; c = next) {
        next = c->next;
        free(c);
    }
    free(a);
}

void *vec_grow(Arena *a, void *data, size_t *cap, size_t elem_size) {
    size_t new_cap = *cap ? *cap * 2 : 8;
    if (new_cap < *cap || new_cap > SIZE_MAX / elem_size) out_of_memory();
    void *p;
    if (a) {
        p = arena_alloc(a, new_cap * elem_size);
        if (*cap) memcpy(p, data, *cap * elem_size);
    } else {
        p = realloc(data, new_cap * elem_size);
        if (!p) out_of_memory();
    }
    *cap = new_cap;
    return p;
}

int utf8_decode(const char *s, const char *end, uint32_t *cp) {
    if (s >= end) return 0;
    const unsigned char *u = (const unsigned char *)s;
    unsigned char b = u[0];
    int n;
    uint32_t c, min;
    if (b < 0x80) { *cp = b; return 1; }
    else if ((b & 0xE0) == 0xC0) { n = 2; c = b & 0x1F; min = 0x80; }
    else if ((b & 0xF0) == 0xE0) { n = 3; c = b & 0x0F; min = 0x800; }
    else if ((b & 0xF8) == 0xF0) { n = 4; c = b & 0x07; min = 0x10000; }
    else return 0;
    if (end - s < n) return 0;
    for (int i = 1; i < n; i++) {
        if ((u[i] & 0xC0) != 0x80) return 0;
        c = c << 6 | (u[i] & 0x3F);
    }
    if (c < min || c > 0x10FFFF || (c >= 0xD800 && c <= 0xDFFF)) return 0;
    *cp = c;
    return n;
}

int utf8_encode(uint32_t cp, char out[4]) {
    if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return 0;
    if (cp < 0x80) { out[0] = (char)cp; return 1; }
    int n = cp < 0x800 ? 2 : cp < 0x10000 ? 3 : 4;
    static const unsigned char lead[] = { 0, 0, 0xC0, 0xE0, 0xF0 };
    for (int i = n - 1; i > 0; i--, cp >>= 6) out[i] = (char)(0x80 | (cp & 0x3F));
    out[0] = (char)(lead[n] | cp);
    return n;
}

size_t utf8_count(const char *s, size_t len) {
    size_t n = 0;
    for (size_t i = 0; i < len; i++)
        if (((unsigned char)s[i] & 0xC0) != 0x80) n++;
    return n;
}

static uint32_t fold(uint32_t c) {
    if (c >= 'A' && c <= 'Z') return c + ('a' - 'A');
    if (c >= 0x410 && c <= 0x42F) return c + 0x20;
    if (c == 0x401) return 0x451;
    return c;
}

bool name_fold_equal(const char *a, const char *b) {
    const char *ae = a + strlen(a), *be = b + strlen(b);
    while (a < ae && b < be) {
        uint32_t ca, cb;
        int na = utf8_decode(a, ae, &ca), nb = utf8_decode(b, be, &cb);
        if (na == 0 || nb == 0 || fold(ca) != fold(cb)) return false;
        a += na; b += nb;
    }
    return a == ae && b == be;
}
