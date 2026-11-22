#include "header.h"

#include <limits.h>
#include <setjmp.h>
#include <string.h>

static const struct { const char *text; HeaderWord word; } words[] = {
    { "язык", HE_LANGUAGE }, { "машина", HE_MACHINE },
    { "описание", HE_DESCRIPTION }, { "описания", HE_DESCRIPTION }, { "нужно", HE_NEED },
    { "библиотека", HE_LIBRARY },
    { "language", HE_LANGUAGE }, { "machine", HE_MACHINE },
    { "description", HE_DESCRIPTION }, { "descriptions", HE_DESCRIPTION }, { "needs", HE_NEED },
    { "library", HE_LIBRARY },
};

static bool is_english(const Token *t) { return !(t->text[0] & 0x80); }

/* A file should spell its header words and keywords in one language: warns once, at the
   first word in the other language than the file's first. Operators do not count. */
static void check_spellings(Diag *d, const Token *t, const HeaderEntry *es, size_t nes, size_t body) {
    const Token *first = NULL;
    size_t e = 0;
    for (size_t i = 0; t[i].kind != T_EOF; i++) {
        bool word = i < body ? e < nes && es[e].loc.line == t[i].loc.line && es[e].loc.col == t[i].loc.col
                             : t[i].kind >= T_BEGIN && t[i].kind <= T_OPEN;
        if (!word) continue;
        if (i < body) e++;
        if (!first) first = &t[i];
        else if (is_english(&t[i]) != is_english(first)) {
            diag_warn(d, W_MIXED_KEYWORDS, t[i].loc, "'%s' is %s, but this file began with the %s '%s'; use one language for keywords",
                      t[i].text, is_english(&t[i]) ? "English" : "Russian", is_english(first) ? "English" : "Russian", first->text);
            return;
        }
    }
}

static bool is_part(const Token *t) { return t->kind == T_NAME || t->kind == T_NUMBER; }
static bool is_hyphen(const Token *t) { return t->kind == T_MINUS && strcmp(t->text, "-") == 0; }

/* b starts where a ends: no space between them. */
static bool adjacent(const Token *a, const Token *b) {
    return a->loc.line == b->loc.line && b->loc.col == a->loc.col + utf8_count(a->text, a->len);
}

/* Reads `part { "-" part }` starting at the part t[*i]. t ends with T_EOF. */
static Id read_id(Arena *a, Diag *d, const Token *t, size_t *i) {
    const size_t first = *i;
    size_t last = first;
    while (is_hyphen(&t[last + 1]) && adjacent(&t[last], &t[last + 1])) {
        const Token *p = &t[last + 2];
        if (!is_part(p) || !adjacent(&t[last + 1], p))
            diag_fail(d, E_HEADER_SYNTAX, p->loc, "expected a word or a number right after '-' in an id");
        last += 2;
    }
    *i = last + 1;

    Id id = { .loc = t[first].loc };
    size_t name_end = last + 1;
    if (t[last].kind == T_NUMBER) {
        if (last == first) diag_fail(d, E_HEADER_SYNTAX, t[first].loc, "an id cannot be only a number");
        unsigned v = 0;
        for (const char *c = t[last].text; *c; c++) {
            unsigned digit = (unsigned)(*c - '0');
            if (v > (UINT_MAX - digit) / 10)
                diag_fail(d, E_HEADER_SYNTAX, t[last].loc, "version %s is too large", t[last].text);
            v = v * 10 + digit;
        }
        id.version = v; id.has_version = true;
        name_end = last - 1;
    }
    size_t len = 0;
    for (size_t k = first; k < name_end; k++) len += t[k].len;
    char *name = arena_alloc(a, len + 1), *p = name;
    for (size_t k = first; k < name_end; k++) { memcpy(p, t[k].text, t[k].len); p += t[k].len; }
    id.name = name;
    return id;
}

/* An entry starting at t[*i]; t[*i .. ] reaches a T_BEGIN before T_EOF. */
static HeaderEntry read_entry(Arena *a, Diag *d, const Token *t, size_t *i) {
    const Token *w = &t[*i];
    if (w->kind != T_NAME) diag_fail(d, E_HEADER_SYNTAX, w->loc, "expected a header entry word, found '%s'", w->text);
    struct { HeaderItem *data; size_t len, cap; } items = { 0 };
    size_t k = *i + 1;
    for (;;) {
        const Token *x = &t[k];
        HeaderItem it = { .loc = x->loc };
        if (x->kind == T_STRING) { it.is_string = true; it.text = x->text; k++; }
        else if (is_part(x)) it.id = read_id(a, d, t, &k);
        else diag_fail(d, E_HEADER_SYNTAX, x->loc, "expected an id or a string in entry '%s', found '%s'", w->text, x->text);
        VEC_PUSH(a, items, it);
        if (t[k].kind == T_COMMA) { k++; continue; }
        if (t[k].kind == T_SEMI) { k++; break; }
        diag_fail(d, E_HEADER_SYNTAX, t[k].loc, "expected ',' or ';' in entry '%s', found '%s'", w->text, t[k].text);
    }
    *i = k;

    size_t n = 0;
    while (n < sizeof words / sizeof words[0] && strcmp(words[n].text, w->text) != 0) n++;
    if (n == sizeof words / sizeof words[0]) diag_fail(d, E_HEADER_UNKNOWN, w->loc, "unknown header entry '%s'", w->text);
    HeaderEntry e = { words[n].word, w->loc, items.data, items.len };

    bool strings = e.word == HE_DESCRIPTION;
    for (size_t j = 0; j < e.nitems; j++)
        if (e.items[j].is_string != strings)
            diag_fail(d, E_HEADER_UNKNOWN, e.items[j].loc, "entry '%s' takes %s only", w->text, strings ? "strings" : "ids");
    if (e.word != HE_DESCRIPTION && e.word != HE_NEED && e.nitems > 1)
        diag_fail(d, E_HEADER_UNKNOWN, e.items[1].loc, "entry '%s' takes exactly one id", w->text);
    if (e.word == HE_LIBRARY && !e.items[0].id.has_version)
        diag_fail(d, E_HEADER_SYNTAX, e.items[0].loc, "entry 'библиотека' needs a version: '%s-N'", e.items[0].id.name);
    return e;
}

Header header_parse(Arena *a, Diag *d, TokenVec all, bool strict) {
    Header h = { 0 };
    const Token *t = all.data;
    size_t body = 0;
    while (t[body].kind != T_BEGIN && t[body].kind != T_EOF) body++;
    if (t[body].kind == T_EOF) return h;
    h.body = body;
    if (body && strict)
        diag_fail(d, E_HEADER_IN_STRICT, t[0].loc, "a program header is not allowed under --strict-1972");

    struct { HeaderEntry *data; size_t len, cap; } es = { 0 };
    bool seen[HE_LIBRARY + 1] = { false };
    for (size_t i = 0; i < body;) {
        const Token *w = &t[i];
        HeaderEntry e = read_entry(a, d, t, &i);
        if (e.word == HE_LANGUAGE || e.word == HE_MACHINE || e.word == HE_LIBRARY) {
            if (seen[e.word]) diag_fail(d, E_HEADER_DUP, e.loc, "entry '%s' appears twice", w->text);
            seen[e.word] = true;
        }
        if (e.word == HE_LANGUAGE && es.len)
            diag_fail(d, E_HEADER_ORDER, e.loc, "entry 'язык' must be the first entry of the header");
        VEC_PUSH(a, es, e);
    }
    h.entries = es.data; h.nentries = es.len;
    check_spellings(d, t, es.data, es.len, body);
    return h;
}

bool id_parse(Arena *a, const char *text, Id *out) {
    size_t n = strlen(text);
    if (n >= 3 && memcmp(text, "\xEF\xBB\xBF", 3) == 0) return false;   /* lex would skip it */
    Diag d = { 0 };
    if (setjmp(d.jb)) return false;
    const Token *t = lex(a, &d, text, n, false, 0).data;
    if (!is_part(&t[0]) || t[0].loc.line != 1 || t[0].loc.col != 1) return false;
    size_t i = 0;
    Id id = read_id(a, &d, t, &i);
    if (t[i].kind != T_EOF || !adjacent(&t[i - 1], &t[i])) return false;
    id.loc = (SrcLoc){ 0 };
    *out = id;
    return true;
}
