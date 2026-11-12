#include "translate.h"
#include "lower.h"
#include "backend.h"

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
    library_entry_check(d, &out->header, d->files.len ? d->files.data[0] : "");
    out->config = config_resolve(a, d, &out->header, sel, feature_table, feature_count);
    out->config.has_backend = backend_find(out->config.machine, NULL) != NULL;
    const Profile *p = out->config.machine;
    size_t body = out->header.body;
    TokenVec prog = { out->tokens.data + body, out->tokens.len - body, out->tokens.len - body };
    if (!config_has(&out->config, "строки"))
        for (size_t i = 0; i < prog.len; i++)
            if (prog.data[i].kind == T_STRING)
                diag_fail(d, E_BAD_CHAR, prog.data[i].loc, "the character '\"' is not an EPSILON symbol");
    if (upto == STAGE_HEADER) return true;

    out->expanded = expand_open(a, d, p, prog);
    if (upto == STAGE_EXPAND) return true;

    out->ast = parse(a, d, p, out->expanded.tokens, strict);
    if (upto == STAGE_PARSE) return true;

    out->sema = sema_check(a, d, p, out->ast, out->expanded.macros, out->expanded.nmacros);
    if (upto == STAGE_SEMA) return true;

    out->ir = lower(a, d, &out->config, out->ast, out->sema);
    if (upto == STAGE_LOWER) return true;

    return true;
}
