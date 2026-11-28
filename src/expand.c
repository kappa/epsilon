#include "expand.h"

#include <string.h>

enum { DEPTH_MAX = 256, EXPANDED_TOKENS_MAX = 4000000 };

typedef struct {
    MacroName id; size_t keylen; uint32_t scope;   /* keylen: bytes before any NAME_MARK; scope: see name_scope() */
    const Token *name;
    size_t nformals;
    const Token *body; size_t nbody;       /* between the outer начало and конец */
    const int32_t *formal_of;              /* per body token: index of the formal it names, or -1 */
} Macro;

typedef struct { const Token *data; size_t len; } Slice;

typedef struct {
    Arena *a; Diag *d; const Machine *machine;
    TokenVec out;
    struct { Macro *data; size_t len, cap; } macros;
    size_t *slots, nslots;                 /* open addressing: macro index + 1, 0 = empty */
    size_t copied;                         /* tokens produced by substitution, emitted or not */
} Expander;

static bool is_name(const Token *t) { return t->kind == T_NAME || t->kind == T_PNAME; }

/* Bytes of the significant prefix of a name (see name_key). */
static size_t key_len(const Machine *machine, const Token *t) {
    if (machine->sig_chars == 0) return t->len;
    const char *s = t->text, *end = t->text + t->len;
    for (unsigned n = 0; s < end && n < machine->sig_chars; n++) {
        uint32_t cp;
        int used = utf8_decode(s, end, &cp);
        s += used ? used : 1;
    }
    return (size_t)(s - t->text);
}

/* The file a name is private to, or 0 for a name of the main file or a global name (see name_key). */

static bool same_key(const Machine *machine, const Token *a, const Token *b) {
    size_t n = key_len(machine, a);
    return n == key_len(machine, b) && memcmp(a->text, b->text, n) == 0 && name_scope(a) == name_scope(b);
}

static size_t hash(const char *s, size_t n) {
    size_t h = 2166136261u;
    for (size_t i = 0; i < n; i++) h = (h ^ (unsigned char)s[i]) * 16777619u;
    return h;
}

static Macro *find(Expander *x, const Token *t) {
    if (!x->nslots) return NULL;
    size_t n = key_len(x->machine, t);
    for (size_t i = hash(t->text, n) & (x->nslots - 1); x->slots[i]; i = (i + 1) & (x->nslots - 1)) {
        Macro *m = &x->macros.data[x->slots[i] - 1];
        if (m->keylen == n && memcmp(m->id.key, t->text, n) == 0 && m->scope == name_scope(t)) return m;
    }
    return NULL;
}

static void insert_slot(size_t *slots, size_t nslots, const Macro *m, size_t index) {
    size_t i = hash(m->id.key, m->keylen) & (nslots - 1);
    while (slots[i]) i = (i + 1) & (nslots - 1);
    slots[i] = index + 1;
}

static void add_macro(Expander *x, Macro m) {
    VEC_PUSH(x->a, x->macros, m);
    if (x->macros.len * 2 > x->nslots) {
        size_t n = x->nslots ? x->nslots * 2 : 64;
        x->slots = arena_alloc(x->a, n * sizeof *x->slots);
        x->nslots = n;
        for (size_t i = 0; i < x->macros.len; i++) insert_slot(x->slots, n, &x->macros.data[i], i);
    } else {
        insert_slot(x->slots, x->nslots, &x->macros.data[x->macros.len - 1], x->macros.len - 1);
    }
}

static void emit(Expander *x, const Token *t) {
    if (x->out.len >= EXPANDED_TOKENS_MAX)
        diag_fail(x->d, E_OPEN_SIZE, t->loc, "expanded program exceeds %u tokens", (unsigned)EXPANDED_TOKENS_MAX);
    VEC_PUSH(x->a, x->out, *t);
}

static bool starts_statement(TokKind before) { return before == T_BEGIN || before == T_SEMI || before == T_COLON; }

static bool call_position(const Expander *x) { return x->out.len && starts_statement(x->out.data[x->out.len - 1].kind); }

/* Location of s[j], or of `fallback` past the end of the sequence. */
static SrcLoc loc_at(const Token *s, size_t n, size_t j, const Token *fallback) {
    return j < n ? s[j].loc : fallback->loc;
}

/* Nested declarations must not mention a formal of the enclosing one. */
static void check_inner(Expander *x, const Macro *m) {
    bool inside = false;
    unsigned depth = 0;
    for (size_t i = 0; i < m->nbody; i++) {
        const Token *t = &m->body[i];
        if (!inside) { inside = t->kind == T_OPEN; depth = 0; continue; }
        if (t->kind == T_BEGIN) depth++;
        else if (t->kind == T_END && depth && --depth == 0) inside = false;
        else if (m->formal_of[i] >= 0)
            diag_fail(x->d, E_OPEN_FORMAL_IN_INNER, t->loc,
                      "formal '%s' of open procedure '%s' is used inside a nested open procedure declaration",
                      t->text, m->name->text);
    }
}

/* Index of the formal in slots (open addressing: formal index + 1, 0 = empty) with t's key, or -1. */
static int32_t formal_slot(const Expander *x, const size_t *slots, size_t nslots, const Token *formals,
                           const Token *t, size_t *empty) {
    for (size_t i = hash(t->text, key_len(x->machine, t)) & (nslots - 1);; i = (i + 1) & (nslots - 1)) {
        if (!slots[i]) { *empty = i; return -1; }
        if (same_key(x->machine, t, &formals[slots[i] - 1])) return (int32_t)(slots[i] - 1);
    }
}

/* Rejects a repeated formal and maps every body token to the formal it names. */
static const int32_t *map_formals(Expander *x, const Token *formals, size_t nformals, const Token *body, size_t nbody) {
    int32_t *formal_of = arena_alloc(x->a, (nbody ? nbody : 1) * sizeof *formal_of);
    size_t nslots = 1, empty;
    while (nslots < 2 * nformals) nslots *= 2;
    size_t *slots = arena_alloc(x->a, nslots * sizeof *slots);
    for (size_t f = 0; f < nformals; f++) {
        if (formal_slot(x, slots, nslots, formals, &formals[f], &empty) >= 0)
            diag_fail(x->d, E_DUP_NAME, formals[f].loc, "formal '%s' is repeated", formals[f].text);
        slots[empty] = f + 1;
    }
    for (size_t b = 0; b < nbody; b++)
        formal_of[b] = nformals && is_name(&body[b]) ? formal_slot(x, slots, nslots, formals, &body[b], &empty) : -1;
    return formal_of;
}

/* s[i] is T_OPEN and `starts` tells whether it begins a statement. Records the declaration,
   and those nested in it, and returns the index after its конец.
   [SYS72] §1.7.3.1 а): a declaration inside a body is an ordinary declaration, and no
   declaration is copied when a body is inserted. */
static size_t define(Expander *x, const Token *s, size_t n, size_t i, bool starts, unsigned nesting) {
    const Token *open = &s[i];
    size_t j = i + 1;
    if (nesting >= DEPTH_MAX)
        diag_fail(x->d, E_NESTING, open->loc, "open procedure declarations nested deeper than %u levels", (unsigned)DEPTH_MAX);
    if (!starts)
        diag_fail(x->d, E_OPEN_SYNTAX, open->loc, "an open procedure declaration must start a statement");
    if (j >= n || s[j].kind != T_PROC)
        diag_fail(x->d, E_OPEN_SYNTAX, loc_at(s, n, j, open), "expected 'процедура' after 'открытая'");
    if (++j >= n || !is_name(&s[j]))
        diag_fail(x->d, E_OPEN_SYNTAX, loc_at(s, n, j, open), "expected the name of the open procedure");
    Macro m = { .name = &s[j++] };

    struct { Token *data; size_t len, cap; } formals = { 0 };
    if (j < n && s[j].kind == T_LPAREN) {
        for (j++;; j++) {
            if (j >= n || !is_name(&s[j]))
                diag_fail(x->d, E_OPEN_SYNTAX, loc_at(s, n, j, open), "expected a formal parameter name");
            VEC_PUSH(x->a, formals, s[j]);
            if (++j < n && s[j].kind == T_COMMA) continue;
            if (j < n && s[j].kind == T_RPAREN) { j++; break; }
            diag_fail(x->d, E_OPEN_SYNTAX, loc_at(s, n, j, open), "expected ',' or ')' in the formal parameter list");
        }
    }
    if (j >= n || s[j].kind != T_SEMI)
        diag_fail(x->d, E_OPEN_SYNTAX, loc_at(s, n, j, open), "expected ';' after the open procedure header");
    if (++j >= n || s[j].kind != T_BEGIN)
        diag_fail(x->d, E_OPEN_SYNTAX, loc_at(s, n, j, open), "expected 'начало' to open the procedure body");
    size_t body = ++j;
    for (unsigned depth = 1;; j++) {
        if (j >= n)
            diag_fail(x->d, E_OPEN_SYNTAX, open->loc, "open procedure '%s' has no matching 'конец'", m.name->text);
        if (s[j].kind == T_BEGIN) depth++;
        else if (s[j].kind == T_END && --depth == 0) break;
    }
    if (j + 1 < n && s[j + 1].kind != T_SEMI && s[j + 1].kind != T_END)
        diag_fail(x->d, E_OPEN_SYNTAX, s[j + 1].loc, "expected ';' or 'конец' after the open procedure declaration");

    if (find(x, m.name))
        diag_fail(x->d, E_DUP_NAME, m.name->loc, "open procedure '%s' is already declared", m.name->text);
    m.id = (MacroName){ name_key(x->a, x->machine, m.name->text, m.name->len, m.name->loc.file), m.name->loc };
    m.keylen = key_len(x->machine, m.name);
    m.scope = name_scope(m.name);
    m.nformals = formals.len;
    m.body = s + body; m.nbody = j - body;
    m.formal_of = map_formals(x, formals.data, formals.len, m.body, m.nbody);
    check_inner(x, &m);
    TokenVec own = { 0 };
    bool nested = false;
    for (size_t k = body; k < j;) {
        if (s[k].kind != T_OPEN) { VEC_PUSH(x->a, own, s[k]); k++; continue; }
        k = define(x, s, j, k, starts_statement(s[k - 1].kind), nesting + 1);
        nested = true;
    }
    if (nested) {
        m.body = own.data; m.nbody = own.len;
        m.formal_of = map_formals(x, formals.data, formals.len, m.body, m.nbody);
    }
    if (find(x, m.name))
        diag_fail(x->d, E_DUP_NAME, m.name->loc, "open procedure '%s' is already declared", m.name->text);
    add_macro(x, m);
    return j + 1;
}

static void scan(Expander *x, const Token *s, size_t n, unsigned depth);

static void push_copy(Expander *x, TokenVec *v, Token t, const Token *site) {
    if (++x->copied > EXPANDED_TOKENS_MAX)
        diag_fail(x->d, E_OPEN_SIZE, site->loc, "open procedure expansion produces more than %u tokens",
                  (unsigned)EXPANDED_TOKENS_MAX);
    VEC_PUSH(x->a, *v, t);
}

/* s[i] is a call of m. Splices the substituted body and returns the index after the call. */
static size_t call(Expander *x, const Macro *m, const Token *s, size_t n, size_t i, unsigned depth) {
    const Token *site = &s[i];
    size_t j = i + 1;
    struct { Slice *data; size_t len, cap; } actuals = { 0 };
    if (j < n && s[j].kind == T_LPAREN) {
        const Token *lparen = &s[j++];
        if (j < n && s[j].kind == T_RPAREN)
            diag_fail(x->d, E_OPEN_SYNTAX, s[j].loc, "empty parentheses; a call with no actuals is written without them");
        for (size_t start = j, nest = 0;; j++) {
            if (j >= n)
                diag_fail(x->d, E_OPEN_SYNTAX, lparen->loc, "actual parameters of '%s' are not closed by ')'",
                          site->text);
            TokKind k = s[j].kind;
            if (k == T_LPAREN || k == T_LBRACK) { nest++; continue; }
            if ((k == T_RPAREN || k == T_RBRACK) && nest) { nest--; continue; }
            if (k == T_RBRACK) diag_fail(x->d, E_OPEN_SYNTAX, s[j].loc, "unbalanced ']' in actual parameters");
            if (nest || (k != T_RPAREN && k != T_COMMA)) continue;
            VEC_PUSH(x->a, actuals, (Slice){ s + start, j - start });
            start = j + 1;
            if (k == T_RPAREN) { j++; break; }
        }
    }
    if (depth >= DEPTH_MAX)
        diag_fail(x->d, E_OPEN_DEPTH, site->loc, "open procedures nested deeper than %u levels", (unsigned)DEPTH_MAX);
    if (actuals.len != m->nformals)
        diag_fail(x->d, E_OPEN_ARITY, site->loc, "open procedure '%s' takes %zu parameters, %zu given",
                  m->name->text, m->nformals, actuals.len);

    uint32_t exp = (uint32_t)x->d->exps.len;
    VEC_PUSH(x->a, x->d->exps, (Expansion){ site->loc, m->name->text, false });

    TokenVec body = { 0 };
    for (size_t b = 0; b < m->nbody; b++) {
        const Token *t = &m->body[b];
        int32_t f = m->formal_of[b];
        if (f >= 0) {   /* f < nformals == actuals.len, so actuals.data is set */
            /* NOLINTNEXTLINE(clang-analyzer-core.NullDereference) */
            for (size_t k = 0; k < actuals.data[f].len; k++) push_copy(x, &body, actuals.data[f].data[k], site);
        } else {
            Token c = *t;
            c.loc.exp = exp;
            push_copy(x, &body, c, site);
        }
    }
    scan(x, body.data, body.len, depth + 1);
    return j;
}

static void scan(Expander *x, const Token *s, size_t n, unsigned depth) {
    for (size_t i = 0; i < n;) {
        const Macro *m = NULL;
        if (s[i].kind == T_OPEN) { i = define(x, s, n, i, call_position(x), 0); continue; }
        if (is_name(&s[i]) && call_position(x) && !(i + 1 < n && s[i + 1].kind == T_COLON)) m = find(x, &s[i]);
        if (m) { i = call(x, m, s, n, i, depth); continue; }
        emit(x, &s[i++]);
    }
}

Expanded expand_open(Arena *a, Diag *d, const Machine *machine, TokenVec in) {
    Expander x = { .a = a, .d = d, .machine = machine };
    if (d->exps.len == 0) VEC_PUSH(a, d->exps, (Expansion){ { 0, 0, 0, 0 }, NULL, false });
    scan(&x, in.data, in.len - 1, 0);                      /* in.data[in.len - 1] is T_EOF */
    VEC_PUSH(a, x.out, in.data[in.len - 1]);

    Expanded e = { x.out, NULL, x.macros.len };
    if (e.nmacros) {
        e.macros = arena_alloc(a, e.nmacros * sizeof *e.macros);
        for (size_t i = 0; i < e.nmacros; i++) e.macros[i] = x.macros.data[i].id;
    }
    return e;
}
