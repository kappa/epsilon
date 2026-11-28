#include "translate.h"
#include "lower.h"
#include "backend.h"
#include "construct.h"

#include <string.h>

/* prog, with each needed file's body and a ';' inserted after its
   начало, in the order of c->needed (docs/program-header.md, "What happens to a needed file"). */
static TokenVec splice(Arena *a, TokenVec prog, const Config *c) {
    if (!c->nneeded || prog.data[0].kind != T_BEGIN) return prog;   /* an empty file has no начало */
    size_t len = prog.len;
    for (size_t i = 0; i < c->nneeded; i++) len += c->needed[i].nbody + 1;   /* an empty body adds nothing */
    TokenVec v = { arena_alloc(a, len * sizeof *v.data), 0, len };
    v.data[v.len++] = prog.data[0];
    for (size_t i = 0; i < c->nneeded; i++) {
        const Needed *n = &c->needed[i];
        if (!n->nbody) continue;
        memcpy(v.data + v.len, n->body, n->nbody * sizeof *n->body);
        v.len += n->nbody;
        v.data[v.len++] = (Token){ T_SEMI, ";", 1, n->end };
    }
    memcpy(v.data + v.len, prog.data + 1, (prog.len - 1) * sizeof *prog.data);
    v.len += prog.len - 1;
    return v;
}

/* A string is allowed only in a file whose own header selects строки
   (docs/program-header.md, "A header governs its own file"). */
static void check_strings(Diag *d, TokenVec prog, const Config *c) {
    for (size_t i = 0; i < prog.len; i++) {
        const Token *t = &prog.data[i];
        if (t->kind != T_STRING) continue;
        bool allowed = t->loc.file == 0 && config_has(c, "строки");
        for (size_t k = 0; k < c->nneeded && !allowed; k++)
            allowed = c->needed[k].file == t->loc.file && features_have(c->needed[k].features, c->needed[k].nfeatures, "строки");
        if (!allowed) diag_fail(d, E_BAD_CHAR, t->loc, "the character '\"' is not an EPSILON symbol");
    }
}

/* rank[f]: the position of file f in load order; needed files in splice order, the main file last. */
static const uint32_t *load_ranks(Arena *a, const Diag *d, const Config *c) {
    uint32_t *rank = arena_alloc(a, (d->files.len + 1) * sizeof *rank);
    for (size_t i = 0; i < d->files.len; i++) rank[i] = (uint32_t)c->nneeded;
    for (size_t i = 0; i < c->nneeded; i++) rank[c->needed[i].file] = (uint32_t)i;
    return rank;
}

bool translate(Arena *a, Diag *d, const Selection *sel, const char *src, size_t n,
               bool strict, Stage upto, Translation *out) {
    *out = (Translation){0};
    if (setjmp(d->jb)) return false;

    if (n > TRANSLATE_SOURCE_MAX)
        diag_fail(d, E_SOURCE_TOO_BIG, (SrcLoc){1, 1, 0, 0},
                  "source is %zu bytes; the limit is %u", n, (unsigned)TRANSLATE_SOURCE_MAX);

    out->tokens = lex(a, d, src, n, strict, 0);
    if (upto == STAGE_LEX) return true;

    const Token *toks = out->tokens.data;
    size_t first_begin = 0;
    while (toks[first_begin].kind != T_BEGIN && toks[first_begin].kind != T_EOF) first_begin++;
    if (toks[first_begin].kind == T_EOF && first_begin > 0)   /* no начало: no header (docs/program-header.md, "Position and extent") */
        diag_fail(d, E_SYNTAX, toks[0].loc, "expected 'начало', found '%s'", toks[0].text);

    out->header = header_parse(a, d, out->tokens, strict);
    library_entry_check(a, d, &out->header, d->files.len ? d->files.data[0] : "");
    out->config = config_resolve(a, d, &out->header, sel, feature_table, feature_count);
    out->config.has_backend = backend_find(out->config.machine, NULL) != NULL;
    const Machine *p = out->config.machine;
    TokenVec prog = splice(a, join_spaced(a, d, toks + out->header.body, out->tokens.len - out->header.body), &out->config);
    out->program = prog;
    check_strings(d, prog, &out->config);
    if (upto == STAGE_HEADER) return true;

    out->expanded = expand_open(a, d, p, prog);
    out->expanded.tokens = construct_expand(a, d, &out->config, out->expanded.tokens);
    if (upto == STAGE_EXPAND) return true;

    out->ast = parse(a, d, p, out->expanded.tokens, strict);
    if (upto == STAGE_PARSE) return true;

    out->sema = sema_check(a, d, p, out->ast, out->expanded.macros, out->expanded.nmacros,
                           load_ranks(a, d, &out->config), d->files.len, strict);
    if (upto == STAGE_SEMA) return true;

    out->ir = lower(a, d, &out->config, out->ast, out->sema);
    if (upto == STAGE_LOWER) return true;

    return true;
}
