#include "helpers.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The arena of the last run stays alive until the next one, because `last`
   (its expansion chain), the returned token texts and the AST point into it. */
static Arena *last_arena;
static Diag last;
static char out_buf[8192];

static void release_last(void) { arena_free(last_arena); last_arena = NULL; }

/* Translates src into a fresh arena, recording the outcome in `last`. */
static bool run(const char *src, const char *profile, bool strict, Stage upto, Translation *t) {
    const Profile *p = profile_find(profile);
    if (!p) { fprintf(stderr, "helpers: unknown profile '%s'\n", profile); abort(); }
    if (last_arena) release_last();
    else atexit(release_last);
    last_arena = arena_new();
    last = (Diag){ .file = "test.eps" };
    return translate(last_arena, &last, p, src, strlen(src), strict, upto, t);
}

/* Joins one string per token up to T_EOF into out_buf. */
static const char *join(const TokenVec *v, const char *(*text)(const Token *, char *, size_t)) {
    char tmp[512];
    size_t used = 0; out_buf[0] = '\0';
    for (size_t i = 0; i < v->len && v->data[i].kind != T_EOF && used < sizeof out_buf; i++)
        used += (size_t)snprintf(out_buf + used, sizeof out_buf - used, "%s%s", i ? " " : "",
                                 text(&v->data[i], tmp, sizeof tmp));
    return out_buf;
}

static const char *kind_text(const Token *t, char *buf, size_t n) { (void)buf; (void)n; return tok_name(t->kind); }

static const char *source_text(const Token *t, char *buf, size_t n) {
    if (t->kind != T_QUOTED) return t->text;
    snprintf(buf, n, "'%s'", t->text);
    return buf;
}

ErrCode t_err(const char *src, const char *profile, Stage upto) {
    Translation t;
    run(src, profile, false, upto, &t);
    return last.code;
}

const char *t_kinds(const char *src, bool strict) {
    Translation t;
    if (!run(src, "portable-45", strict, STAGE_LEX, &t)) return err_name(last.code);
    return join(&t.tokens, kind_text);
}

const char *t_expanded(const char *src) {
    Translation t;
    if (!run(src, "portable-45", false, STAGE_EXPAND, &t)) return err_name(last.code);
    return join(&t.expanded.tokens, source_text);
}

Program *t_parse(const char *src) {
    Translation t;
    if (!run(src, "portable-45", false, STAGE_PARSE, &t)) return NULL;
    return t.ast;
}

SrcLoc t_loc(void) { return last.loc; }

const char *t_msg(void) { return last.msg; }
