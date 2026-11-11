#include "translate.h"
#include "lower.h"

bool translate(Arena *a, Diag *d, const Profile *p, const char *src, size_t n,
               bool strict, Stage upto, Translation *out) {
    *out = (Translation){0};
    if (setjmp(d->jb)) return false;

    if (n > TRANSLATE_SOURCE_MAX)
        diag_fail(d, E_SOURCE_TOO_BIG, (SrcLoc){1, 1, 0},
                  "source is %zu bytes; the limit is %u", n, (unsigned)TRANSLATE_SOURCE_MAX);

    out->tokens = lex(a, d, src, n, strict);
    if (upto == STAGE_LEX) return true;

    out->expanded = expand_open(a, d, p, out->tokens);
    if (upto == STAGE_EXPAND) return true;

    out->ast = parse(a, d, p, out->expanded.tokens, strict);
    if (upto == STAGE_PARSE) return true;

    out->sema = sema_check(a, d, p, out->ast, out->expanded.macros, out->expanded.nmacros);
    if (upto == STAGE_SEMA) return true;

    out->ir = lower(a, d, p, out->ast, out->sema);
    if (upto == STAGE_LOWER) return true;

    return true;
}
