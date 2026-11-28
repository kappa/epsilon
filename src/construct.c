#include "construct.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "expand.h"
#include "machine.h"

static const char FEATURE[] = "ВводВывод";

typedef struct { const Token *t; size_t n; } Run;

/* A declared vector. widths: one run of tokens for a plain vector, one per syllable for a
   vector of words. An empty run, used for cells reached through an address, is the whole word. */
typedef struct { const char *name; uint32_t scope; bool words; Run *widths; size_t nwidths; } Vec;

typedef struct {
    Arena *a; Diag *d;
    const Needed *lib;                                  /* the library part; NULL when the main file is it */
    struct { Vec *data; size_t len, cap; } vecs;
    TokenVec out;
    unsigned serial;
} Maker;

/* The index of the bracket closing the one at t[i], or 0. */
static size_t closer(const Token *t, size_t i) {
    size_t depth = 0;
    for (;; i++) {
        if (t[i].kind == T_EOF) return 0;
        if (t[i].kind == T_LPAREN || t[i].kind == T_LBRACK) depth++;
        if ((t[i].kind == T_RPAREN || t[i].kind == T_RBRACK) && --depth == 0) return i;
    }
}

static void scan_vectors(Maker *m, const Token *t) {
    for (size_t i = 0; t[i].kind != T_EOF; i++) {
        if (t[i].kind != T_VECTOR) continue;
        size_t j = i + 1;
        bool of_words = t[j].kind == T_WORDS_OF;
        if (of_words) j++;
        while (t[j].kind == T_NAME && t[j + 1].kind == T_LBRACK) {
            size_t end = closer(t, j + 1), times = 0, colon = 0;
            if (!end) return;
            for (size_t k = j + 2; k < end && !colon; k++) {
                if (t[k].kind == T_TIMES || t[k].kind == T_STAR) times = k;
                if (t[k].kind == T_COLON) colon = k;
            }
            Vec v = { t[j].text, name_scope(&t[j]), of_words, arena_alloc(m->a, SYLLABLES_MAX * sizeof(Run)), 0 };
            for (size_t from = times + 1, k = from; times && k <= end; k++) {
                if (k < end && t[k].kind != T_COLON) continue;
                if (v.nwidths == SYLLABLES_MAX) { times = 0; break; }
                Run w = { &t[from], k - from };
                v.widths[v.nwidths++] = w;
                from = k + 1;
            }
            if (times) VEC_PUSH(m->a, m->vecs, v);
            j = end + 1;
            if (t[j].kind != T_COMMA) break;
            j++;
        }
    }
}

static const Vec *find_vec(const Maker *m, const Token *t) {
    for (size_t i = m->vecs.len; i-- > 0;)
        if (m->vecs.data[i].scope == name_scope(t) && strcmp(m->vecs.data[i].name, t->text) == 0) return &m->vecs.data[i];
    return NULL;
}

static const struct { const char *text; TokKind kind; } spellings[] = {
    { ":=", T_ASSIGN }, { ";", T_SEMI }, { ":", T_COLON }, { "=", T_EQ }, { "≠", T_NE }, { "?", T_QUESTION },
    { "да", T_YES }, { "на", T_GOTO }, { "→", T_SHR }, { "+", T_PLUS }, { "[", T_LBRACK }, { "]", T_RBRACK },
    { "(", T_LPAREN }, { ")", T_RPAREN }, { ",", T_COMMA }, { "список", T_VECTOR }, { "×", T_TIMES },
};

/* Writes the text of one construct. In `text`, words are separated by spaces:
   $V and $N are the two arguments, $W1 … the widths; @x is a name of this one
   expansion; %x a private name of the library part; anything else is itself. */
static void emit(Maker *m, const char *text, const Token *call, Run v, Run n, const Run *widths) {
    VEC_PUSH(m->a, m->d->exps, ((Expansion){ call->loc, call->text, true }));
    SrcLoc here = call->loc, there = call->loc;
    here.exp = there.exp = (uint32_t)(m->d->exps.len - 1);
    if (m->lib) { there.line = m->lib->end.line; there.col = m->lib->end.col; there.file = m->lib->file; }
    unsigned serial = ++m->serial;
    for (const char *p = text; *p;) {
        while (*p == ' ') p++;
        size_t len = strcspn(p, " ");
        if (!len) break;
        if (*p == '$') {
            Run r = p[1] == 'V' ? v : p[1] == 'N' ? n : widths[strtoul(p + 2, NULL, 10) - 1];
            for (size_t i = 0; i < r.n; i++) VEC_PUSH(m->a, m->out, r.t[i]);
        } else if (*p == '@') {
            size_t size = len + 32;
            char *name = arena_alloc(m->a, size);
            snprintf(name, size, "ь.%u.%.*s", serial, (int)(len - 1), p + 1);   /* a '.' cannot be written in a name */
            VEC_PUSH(m->a, m->out, ((Token){ T_NAME, name, (uint32_t)strlen(name), here }));
        } else {
            bool lib = *p == '%';
            const char *s = arena_strndup(m->a, p + lib, len - lib);
            TokKind kind = *s >= '0' && *s <= '9' ? T_NUMBER : T_NAME;
            for (size_t i = 0; i < sizeof spellings / sizeof *spellings; i++)
                if (strcmp(spellings[i].text, s) == 0) kind = spellings[i].kind;
            VEC_PUSH(m->a, m->out, ((Token){ kind, s, (uint32_t)strlen(s), lib ? there : here }));
        }
        p += len;
    }
}

typedef struct { char *s; size_t len, cap; } Text;

static void add(Text *x, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(x->s + x->len, x->cap - x->len, fmt, ap);
    va_end(ap);
    if (n > 0) x->len += (size_t)n < x->cap - x->len ? (size_t)n : x->cap - x->len - 1;
}

static bool same_name(const Token *a, const Token *b) {
    return a->kind == T_NAME && b->kind == T_NAME && name_scope(a) == name_scope(b) && strcmp(a->text, b->text) == 0;
}

/* Whether the program gives the name `x` an address somewhere: x := ↑…, x := a vector's name,
   x a formal of a closed procedure, or x a label. A guess from the text, for a warning only. */
static bool holds_address(const Maker *m, const Token *t, const Token *x) {
    for (size_t k = 0; t[k].kind != T_EOF; k++) {
        if (t[k].kind == T_PROC && t[k + 1].kind == T_NAME && t[k + 2].kind == T_LPAREN) {
            for (size_t f = k + 3; t[f].kind != T_RPAREN && t[f].kind != T_EOF; f++)
                if (same_name(&t[f], x)) return true;
            continue;
        }
        if (!same_name(&t[k], x)) continue;
        if (t[k + 1].kind == T_COLON) return true;
        if (t[k + 1].kind != T_ASSIGN) continue;
        if (t[k + 2].kind == T_UP) return true;
        if (t[k + 2].kind == T_NAME && t[k + 3].kind != T_LBRACK && find_vec(m, &t[k + 2])) return true;
    }
    return false;
}

/* t[i] is the construct's name and t[i + 1] its '('. Returns the index after its ')'. */
static size_t rewrite(Maker *m, const Token *t, size_t i, bool input) {
    size_t end = closer(t, i + 1), comma = 0, depth = 0, commas = 0;
    for (size_t k = i + 2; end && k < end; k++) {
        if (t[k].kind == T_LPAREN || t[k].kind == T_LBRACK) depth++;
        if (t[k].kind == T_RPAREN || t[k].kind == T_RBRACK) depth--;
        if (t[k].kind == T_COMMA && depth == 0) { commas++; if (!comma) comma = k; }
    }
    if (!end || commas != 1 || comma == i + 2 || comma + 1 == end)
        diag_fail(m->d, E_SYNTAX, t[i].loc, "'%s' takes two arguments: a vector or an address, and how many to %s",
                  t[i].text, input ? "input" : "output");
    Run v = { &t[i + 2], comma - (i + 2) }, n = { &t[comma + 1], end - comma - 1 }, cell = { NULL, 0 };
    const Vec *vec = v.n == 1 && v.t[0].kind == T_NAME ? find_vec(m, v.t) : NULL;
    if (!vec && v.n == 1 && v.t[0].kind == T_NAME && !holds_address(m, t, v.t))
        diag_warn(m->d, W_VALUE_AS_ADDRESS, v.t[0].loc, "'%s' is not a vector and is nowhere given an address: its value will be taken"
                  " as the address of the cells to %s; for '%s' itself write ↑%s", v.t[0].text, input ? "input" : "output", v.t[0].text, v.t[0].text);
    const Run *widths = vec ? vec->widths : &cell;
    size_t units = vec ? vec->nwidths : 1;

    Text x = { arena_alloc(m->a, 256 * (units + 2)), 0, 256 * (units + 2) };
    if (!vec) add(&x, "список @в [ 0 × 45 ] ; @в := $V ; ");
    add(&x, "@н := $N ; @и := 0 ; СВВ := 0 ; СЧВВ := 0 ; @ц : @и = @н ? да @к ; @и := @и + 1 ; ");
    for (size_t u = 0; u < units; u++) {
        char unit[64], width[32] = "45";
        if (!vec) snprintf(unit, sizeof unit, "@в [ @и ]");
        else if (vec->words) snprintf(unit, sizeof unit, "$V [ @и , %zu ]", u + 1);
        else snprintf(unit, sizeof unit, "$V [ @и ]");
        if (widths[u].n) snprintf(width, sizeof width, "$W%zu", u + 1);
        if (input && u > 0)                                /* the input ended between the syllables of a word: inside an element */
            add(&x, "%%ьВвЭл ( %s ) ; СВВ ≠ 1 ? да @п%zu ; СВВ := 7 ; @п%zu : СВВ ≠ 0 ? да @к ; %s := %%ьэл ; ", width, u, u, unit);
        else if (input) add(&x, "%%ьВвЭл ( %s ) ; СВВ ≠ 0 ? да @к ; %s := %%ьэл ; ", width, unit);
        else add(&x, "%%ьВывЭл ( %s , %s ) ; СВВ ≠ 0 ? да @к ; ", unit, width);
    }
    add(&x, "СЧВВ := @и ; на @ц ; @к :");
    emit(m, x.s, &t[i], v, n, widths);
    return end + 1;
}

static const struct { const char *name; bool input; } constructs[] = {
    { "ВВОД", true }, { "input", true }, { "ВЫВОД", false }, { "output", false },
};

TokenVec construct_expand(Arena *a, Diag *d, const Config *c, TokenVec prog) {
    Maker m = { .a = a, .d = d };
    bool any = config_has(c, FEATURE);
    for (size_t k = 0; k < c->nneeded; k++) {
        if (strcmp(c->needed[k].name, FEATURE) == 0) m.lib = &c->needed[k];
        any = any || features_have(c->needed[k].features, c->needed[k].nfeatures, FEATURE);
    }
    if (!any) return prog;
    if (d->exps.len == 0) VEC_PUSH(a, d->exps, ((Expansion){ { 0, 0, 0, 0 }, NULL, false }));
    const Token *t = prog.data;
    scan_vectors(&m, t);
    for (size_t i = 0; i < prog.len;) {
        size_t which = sizeof constructs / sizeof *constructs;
        if (t[i].kind == T_NAME && t[i + 1].kind == T_LPAREN && config_file_has(c, t[i].loc.file, FEATURE))
            for (which = 0; which < sizeof constructs / sizeof *constructs; which++)
                if (strcmp(t[i].text, constructs[which].name) == 0) break;
        if (which < sizeof constructs / sizeof *constructs && i > 0 && t[i - 1].kind == T_PROC)
            diag_fail(d, E_DUP_NAME, t[i].loc, "'%s' is a construct of %s here, so a procedure cannot have that name", t[i].text, FEATURE);
        if (m.out.len >= EXPANDED_TOKENS_MAX)
            diag_fail(d, E_OPEN_SIZE, t[i].loc, "the program exceeds %u tokens once its constructs are written out", (unsigned)EXPANDED_TOKENS_MAX);
        if (which < sizeof constructs / sizeof *constructs) i = rewrite(&m, t, i, constructs[which].input);
        else VEC_PUSH(a, m.out, t[i++]);
    }
    return m.out;
}
