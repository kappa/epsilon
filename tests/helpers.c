#include "helpers.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Diag last;
static char out_buf[8192];

/* Translates src into a, recording the outcome in `last`. */
static bool run(Arena *a, const char *src, const char *profile, bool strict, Stage upto, Translation *t) {
    const Profile *p = profile_find(profile);
    if (!p) { fprintf(stderr, "helpers: unknown profile '%s'\n", profile); abort(); }
    last = (Diag){ .file = "test.eps" };
    return translate(a, &last, p, src, strlen(src), strict, upto, t);
}

ErrCode t_err(const char *src, const char *profile, Stage upto) {
    Arena *a = arena_new(); Translation t;
    run(a, src, profile, false, upto, &t);
    arena_free(a);
    return last.code;
}

const char *t_kinds(const char *src, bool strict) {
    Arena *a = arena_new(); Translation t;
    if (!run(a, src, "portable-45", strict, STAGE_LEX, &t)) {
        arena_free(a);
        return err_name(last.code);
    }
    size_t used = 0; out_buf[0] = '\0';
    for (size_t i = 0; i < t.tokens.len && t.tokens.data[i].kind != T_EOF && used < sizeof out_buf; i++)
        used += (size_t)snprintf(out_buf + used, sizeof out_buf - used, "%s%s", i ? " " : "",
                                 tok_name(t.tokens.data[i].kind));
    arena_free(a);
    return out_buf;
}

SrcLoc t_loc(void) { return last.loc; }

const char *t_msg(void) { return last.msg; }
