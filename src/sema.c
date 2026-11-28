#include "sema.h"

#include <inttypes.h>
#include <limits.h>
#include <string.h>

/* Open addressing from a key to an index; slots hold index + 1, 0 = empty. */
typedef struct { const char **keys; size_t *vals; size_t cap, len; } Map;

static size_t hash(const char *s) {
    size_t h = 2166136261u;
    for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
    return h;
}

static size_t map_get(const Map *m, const char *key) {   /* index + 1, 0 if absent */
    if (!m->cap) return 0;
    for (size_t i = hash(key) & (m->cap - 1); m->vals[i]; i = (i + 1) & (m->cap - 1))
        if (strcmp(m->keys[i], key) == 0) return m->vals[i];
    return 0;
}

static void map_slot(Map *m, const char *key, size_t val) {
    size_t i = hash(key) & (m->cap - 1);
    while (m->vals[i]) i = (i + 1) & (m->cap - 1);
    m->keys[i] = key;
    m->vals[i] = val;
}

/* key must be absent. */
static void map_put(Arena *a, Map *m, const char *key, size_t index) {
    if (2 * (m->len + 1) > m->cap) {
        Map old = *m;
        m->cap = old.cap ? 2 * old.cap : 64;
        m->keys = arena_alloc(a, m->cap * sizeof *m->keys);
        m->vals = arena_alloc(a, m->cap * sizeof *m->vals);
        for (size_t i = 0; i < old.cap; i++)
            if (old.vals[i]) map_slot(m, old.keys[i], old.vals[i]);
    }
    map_slot(m, key, index + 1);
    m->len++;
}

/* pub comes first so a Sema * is a Table *. */
typedef struct {
    Sema pub;
    Map syms, codes, skeletons;          /* skeletons: look-alike skeleton -> first symbol with it */
    struct { Symbol **data; size_t len, cap; } symv;
    struct { CodeSym *data; size_t len, cap; } codev;
} Table;

typedef struct { Arena *a; Diag *d; const Machine *machine; Table *t; const uint32_t *rank; size_t nrank; bool strict;
                 struct { DataWord *data; size_t len, cap; } words; size_t next_word; } Checker;

const Symbol *sema_lookup(const Sema *s, const char *key) {
    const Table *t = (const Table *)s;
    size_t i = map_get(&t->syms, key);
    return i ? t->pub.syms[i - 1] : NULL;
}

const CodeSym *sema_code(const Sema *s, const char *key) {
    const Table *t = (const Table *)s;
    size_t i = map_get(&t->codes, key);
    return i ? &t->pub.codes[i - 1] : NULL;
}

static Symbol *find(Checker *c, const char *key) { return (Symbol *)sema_lookup(&c->t->pub, key); }

/* Cyrillic letters that look like Latin ones, folded to Latin. */
static const char *skeleton(Arena *a, const char *key) {
    static const char *const cyr[] = { "А", "В", "Е", "К", "М", "Н", "О", "Р", "С", "Т", "Х",
                                       "а", "е", "о", "р", "с", "у", "х" };
    static const char lat[] = "ABEKMHOPCTXaeopcyx";
    size_t n = strlen(key), used = 0;
    char *out = arena_alloc(a, n + 1);
    for (size_t i = 0; i < n;) {
        size_t k = 0;
        while (k < sizeof cyr / sizeof *cyr && strncmp(key + i, cyr[k], 2) != 0) k++;
        if (k < sizeof cyr / sizeof *cyr) { out[used++] = lat[k]; i += 2; }
        else out[used++] = key[i++];
    }
    out[used] = '\0';
    return out;
}


static Symbol *add_sym(Checker *c, const char *key, SymKind kind, SrcLoc loc, const char *skel) {
    Table *t = c->t;
    Symbol *s = arena_alloc(c->a, sizeof *s);
    s->key = key; s->kind = kind; s->loc = loc;
    if (symkind_has_storage(kind)) s->storage = t->pub.nstorage++;
    map_put(c->a, &t->syms, key, t->symv.len);
    if (!skel) skel = skeleton(c->a, key);
    if (!map_get(&t->skeletons, skel)) map_put(c->a, &t->skeletons, skel, t->symv.len);
    VEC_PUSH(c->a, t->symv, s);
    t->pub.syms = t->symv.data;
    t->pub.nsyms = t->symv.len;
    return s;
}

static const char *kind_word(SymKind k) {
    static const char *const words[] = { "scalar", "constant", "word", "vector", "vector of words", "label",
                                         "closed procedure", "open procedure" };
    return words[k];
}

/* LS §3.5: reserved prefix (strict only; otherwise a private name), for code names too; machine keys of program names
   must keep a letter. */
static void check_name(Checker *c, const char *key, SrcLoc loc, bool program_name) {
    if (c->strict && name_private(key))
        diag_fail(c->d, E_RESERVED_NAME, loc, "names beginning with 'Ь' or 'ь' are reserved for library internals: '%s'", key);
    if (program_name && key[strspn(key, "0123456789")] == '\0')
        diag_fail(c->d, E_BAD_NAME, loc, "program name '%s' has no letter among its significant characters", key);
}

static uint32_t load_rank(const Checker *c, uint32_t file) { return file < c->nrank ? c->rank[file] : 0; }

/* A public name used incompatibly in two files: reported in the file loaded later, citing the
   other, or the call that expanded it. */
static void clash(Checker *c, const char *key, SrcLoc loc, SymKind kind, const Symbol *old) {
    if (loc.file == old->loc.file) return;
    bool here = load_rank(c, loc.file) > load_rank(c, old->loc.file);
    SrcLoc at = here ? loc : old->loc, other = here ? old->loc : loc;
    char by[sizeof c->d->msg] = "";
    if (other.exp != 0 && other.exp < c->d->exps.len) {
        const Expansion *e = &c->d->exps.data[other.exp];
        snprintf(by, sizeof by, " from the expansion of '%s' called", e->macro);
        other = e->call;
    }
    diag_fail(c->d, E_DUP_NAME, at, "'%s' clashes with the %s '%s'%s at %s:%" PRIu32 ":%" PRIu32, key,
              kind_word(here ? old->kind : kind), key, by, diag_path(c->a, diag_file_name(c->d, other.file)),
              other.line, other.col);
}

/* A name copied by an open-procedure expansion is cited by the call that produced it. */
static _Noreturn void duplicate(Checker *c, const char *key, SrcLoc loc, const Symbol *old) {
    if (old->loc.exp != 0 && old->loc.exp < c->d->exps.len) {
        const Expansion *e = &c->d->exps.data[old->loc.exp];
        diag_fail(c->d, E_DUP_NAME, loc, "'%s' is already declared by the expansion of '%s' called at %" PRIu32 ":%" PRIu32
                  " (%s)", key, e->macro, e->call.line, e->call.col, kind_word(old->kind));
    }
    diag_fail(c->d, E_DUP_NAME, loc, "'%s' is already declared at %" PRIu32 ":%" PRIu32 " (%s)",
              key, old->loc.line, old->loc.col, kind_word(old->kind));
}

static Symbol *declare(Checker *c, const char *key, SrcLoc loc, SymKind kind, bool program_name) {
    check_name(c, key, loc, program_name);
    Symbol *old = find(c, key);
    if (old) clash(c, key, loc, kind, old);
    if (old && old->kind == SY_SCALAR)
        diag_fail(c->d, E_USE_BEFORE_DECL, loc, "'%s' is declared here but was already used as a scalar at %" PRIu32 ":%" PRIu32,
                  key, old->loc.line, old->loc.col);
    if (old) duplicate(c, key, loc, old);
    return add_sym(c, key, kind, loc, NULL);
}

/* read: the scalar comes into existence by being read, not assigned or declared. */
static Symbol *new_scalar(Checker *c, const char *key, SrcLoc loc, bool read) {
    if (read && diag_joined(c->d, loc))
        diag_warn(c->d, W_JOINED_NAME, loc, "'%s' was written with spaces and is a new name; is an operator missing?", key);
    const char *skel = skeleton(c->a, key);
    size_t i = map_get(&c->t->skeletons, skel);
    if (i) diag_warn(c->d, W_CONFUSABLE, loc, "new scalar '%s' looks like the existing name '%s'",
                     key, c->t->pub.syms[i - 1]->key);
    return add_sym(c, key, SY_SCALAR, loc, skel);
}

/* A name used as a value: created as a scalar if unknown. */
static Symbol *value_name(Checker *c, const char *key, SrcLoc loc, bool dest) {
    check_name(c, key, loc, false);
    Symbol *s = find(c, key);
    if (!s) return new_scalar(c, key, loc, !dest);
    bool opaque = c->machine->commands.kind == CS_OPAQUE;
    bool label_as_data = s->kind == SY_LABEL && !(opaque && s->decl->kind == ST_MACHINE) && !s->data;
    /* A data label belongs to its file and the files loaded after it. */
    bool foreign = s->kind == SY_LABEL && s->data && load_rank(c, loc.file) < load_rank(c, s->loc.file);
    if (label_as_data || foreign || s->kind == SY_CLOSED || s->kind == SY_OPEN) clash(c, key, loc, SY_SCALAR, s);
    if (label_as_data)
        diag_fail(c->d, M_LABEL_AS_DATA, loc, "label '%s' is used as data; %s", key,
                  opaque ? "only labels of machine commands may be"
                  : s->jumped ? "it is a jump target, and on this machine a word is either data or a command"
                  : "on this machine only a label on a parenthesised word may be");
    if (s->kind == SY_CLOSED || s->kind == SY_OPEN)
        diag_fail(c->d, E_KIND, loc, "%s '%s' is used as a value", kind_word(s->kind), key);
    return s;
}

/* LS §6.5 has a constant or a scalar. The authors also write a whole word (PR74) and
   the label of a table word ([SYS72] p. 70); value_name has checked that the label is data. */
static bool atom_kind_ok(const Symbol *s) {
    return s->kind == SY_SCALAR || s->kind == SY_CONST || s->kind == SY_WORD || s->kind == SY_LABEL;
}

/* A subscript or vector-length atom. Returns true with *v set if its value is static. */
static bool check_atom(Checker *c, const Atom *x, bool subscript, uint64_t *v) {
    if (x->is_num) { *v = x->num; return true; }
    Symbol *s = value_name(c, x->name, x->loc, false);
    if (!atom_kind_ok(s))
        diag_fail(c->d, E_KIND, x->loc, "%s '%s' cannot be a %s", kind_word(s->kind), x->name,
                  subscript ? "subscript" : "vector length");
    *v = s->value;
    return s->kind == SY_CONST;
}

static unsigned max_subscripts(SymKind k) { return k == SY_WORDVECTOR ? 2 : k == SY_WORD || k == SY_VECTOR ? 1 : 0; }

static void check_ref(Checker *c, const Primary *x, bool dest) {
    Symbol *s = value_name(c, x->name, x->loc, dest);
    if (dest && s->kind == SY_CONST) diag_fail(c->d, E_KIND, x->loc, "constant '%s' cannot be assigned", x->name);
    unsigned most = max_subscripts(s->kind);
    if (x->nidx > most) {
        if (!most) diag_fail(c->d, E_KIND, x->loc, "%s '%s' takes no subscript", kind_word(s->kind), x->name);
        diag_fail(c->d, E_KIND, x->loc, "%s '%s' takes at most %u subscript, not %u",
                  kind_word(s->kind), x->name, most, x->nidx);
    }
    unsigned syl = s->kind == SY_WORD ? 0 : s->kind == SY_WORDVECTOR ? 1 : UINT_MAX;   /* which subscript numbers a syllable */
    for (unsigned i = 0; i < x->nidx; i++) {
        const IndexExpr *ix = &x->idx[i];
        uint64_t v;
        bool known = check_atom(c, &ix->a, true, &v);
        if (ix->op != T_EOF) check_atom(c, &ix->b, true, &(uint64_t){0});
        else if (i == syl && known && (v < 1 || v > s->nwidths))
            diag_fail(c->d, E_SYLLABLE_INDEX, ix->a.loc, "syllable %" PRIu64 " of '%s' does not exist; it has syllables 1 to %u",
                      v, x->name, s->nwidths);
    }
}

static void check_code_name(Checker *c, const Primary *x) {
    if (!sema_code(&c->t->pub, x->name))
        diag_fail(c->d, E_UNDECLARED, x->loc, "code '%s' is not declared before this use", x->name);
}

static void check_operand(Checker *c, const Primary *x) {
    if (x->kind == PR_CODE) check_code_name(c, x);
    else if (x->kind == PR_REF) check_ref(c, x, false);
}

/* The value of an operand that is known at translation: a number, a constant or a code. */
static bool fixed_value(Checker *c, const Primary *x, uint64_t *v) {
    const Symbol *s = x->kind == PR_REF ? find(c, x->name) : NULL;
    if (x->kind == PR_NUM) *v = x->num;
    else if (x->kind == PR_CODE) *v = sema_code(&c->t->pub, x->name)->set.lo;
    else if (s && s->kind == SY_CONST) *v = s->value;
    else return false;
    return true;
}

/* Where the program is in memory every label has an address, whatever it stands on. */
static bool address_of_label(Checker *c, const Primary *x) {
    if (c->machine->commands.kind != CS_OPAQUE || x->kind != PR_REF || x->nidx) return false;
    const Symbol *s = find(c, x->name);
    return s && s->kind == SY_LABEL;
}

static void check_expr(Checker *c, const Expr *e) {
    uint64_t v;
    switch (e->kind) {
    case EX_ADDR:
        if (e->a.kind == PR_STRING) diag_fail(c->d, E_KIND, e->a.loc, "'↑' cannot be applied to a string; the string is already an address");
        if (address_of_label(c, &e->a)) break;
        check_operand(c, &e->a);
        if (fixed_value(c, &e->a, &v))
            diag_warn(c->d, W_CONSTANT_ADDRESS, e->a.loc, "this is the address of a cell shared by every constant of value %" PRIu64
                      "; storing through it does not change the constant", v);
        break;
    case EX_BIN:
        check_operand(c, &e->a);
        check_operand(c, &e->b);
        break;
    case EX_SHIFT:
        check_operand(c, &e->a);
        check_operand(c, &e->b);
        if (fixed_value(c, &e->b, &v) && v > c->machine->word_bits)
            diag_fail(c->d, E_SHIFT_COUNT, e->b.loc, "shift count %" PRIu64 " is larger than the %u-bit word",
                      v, c->machine->word_bits);
        break;
    case EX_PRIM:
        check_operand(c, &e->a);
        break;
    }
}

static void check_widths(Checker *c, const Stmt *s, Symbol *sym, bool syllables) {
    uint64_t sum = 0;
    for (unsigned i = 0; i < as_decl(s)->nwidths; i++) {
        if (as_decl(s)->widths[i] == 0) diag_fail(c->d, E_WIDTH, s->name_loc, "width %u of '%s' is zero", i + 1, s->name);
        sum += as_decl(s)->widths[i];
    }
    if (sum > c->machine->word_bits)
        diag_fail(c->d, E_WIDTH, s->name_loc, "%s of '%s' %s %" PRIu64 " bits; the word has %u",
                  syllables ? "syllables" : "element", s->name, syllables ? "total" : "is", sum, c->machine->word_bits);
    sym->nwidths = as_decl(s)->nwidths;
    memcpy(sym->widths, as_decl(s)->widths, as_decl(s)->nwidths * sizeof *as_decl(s)->widths);
}

static void check_target(Checker *c, const Stmt *s) {
    Symbol *t = find(c, s->name);
    if (!t || t->kind != SY_LABEL) diag_fail(c->d, E_UNDEF_LABEL, s->name_loc, "'%s' is not a label", s->name);
    if (t->data)
        diag_fail(c->d, M_LABEL_AS_DATA, s->name_loc, "'%s' labels a data word; on this machine a word is either data or a command", s->name);
}

static void check_formals(Checker *c, const Stmt *s) {
    for (size_t i = 0; i < as_proc(s)->nformals; i++) {
        const Atom *f = &as_proc(s)->formals[i];
        check_name(c, f->name, f->loc, true);
        for (size_t j = 0; j < i; j++)
            if (strcmp(as_proc(s)->formals[j].name, f->name) == 0)
                diag_fail(c->d, E_DUP_NAME, f->loc, "formal '%s' is repeated", f->name);
        Symbol *old = find(c, f->name);
        if (!old) { new_scalar(c, f->name, f->loc, false); continue; }
        if (symkind_has_storage(old->kind)) continue;
        clash(c, f->name, f->loc, SY_SCALAR, old);
        diag_fail(c->d, E_KIND, f->loc, "%s '%s' cannot be a formal", kind_word(old->kind), f->name);
    }
}

/* docs/machines.md, "The four-field form". */
static void check_command(Checker *c, const Stmt *s) {
    const Command *k = as_call(s)->value <= UINT_MAX ? command_find(c->machine, (unsigned)as_call(s)->value) : NULL;
    if (!k) diag_fail(c->d, M_COMMAND, s->name_loc, "machine %s has no command %" PRIo64, c->machine->id, as_call(s)->value);
    const bool used[3] = { k->a1, k->a2, k->a3 };
    for (int i = 0; i < 3; i++) {
        const Primary *f = &as_call(s)->args[i];
        if (!used[i]) {
            if (f->kind != PR_NUM || f->num != 0)
                diag_fail(c->d, M_COMMAND, f->loc, "field a%d of command %" PRIo64 " is unused and must be 0",
                          i + 1, as_call(s)->value);
        } else if (i < 2) {
            check_operand(c, f);
        } else {
            if (f->kind != PR_REF)
                diag_fail(c->d, E_KIND, f->loc, "field a3 of command %" PRIo64 " is an output and needs a value name",
                          as_call(s)->value);
            check_ref(c, f, true);
        }
    }
}

static void check_stmts(Checker *c, const StmtVec *v);

/* docs/fesm.md, "Data words": `(n)` or `(op, a1, a2, a3)`, all octal; the second is packed 9+12+12+12 as on the M-220. */
static uint64_t data_word(Checker *c, const Stmt *s) {
    static const unsigned four[4] = { 9, 12, 12, 12 };
    const Token *t = as_call(s)->raw.data;
    size_t n = as_call(s)->raw.len, fields = (n + 1) / 2;
    bool shape = (n == 1 || n == 7);
    for (size_t i = 0; shape && i < n; i++) shape = i % 2 ? t[i].kind == T_COMMA : (t[i].kind == T_NUMBER || t[i].kind == T_RADIX);
    if (!shape)
        diag_fail(c->d, E_SYNTAX, s->loc, "this word is data: its block begins at a label that is used as data or stands on numbers only. "
                  "A data word is '(n)' or '(op, a1, a2, a3)' with numbers only, octal unless they have a prefix; "
                  "a command after a table needs another statement between them");
    uint64_t word = 0;
    for (size_t f = 0; f < fields; f++) {
        const Token *num = &t[2 * f];
        unsigned bits = fields == 1 ? c->machine->word_bits : four[f];
        uint64_t v = 0;
        if (num->kind == T_RADIX && !radix_value(num, (UINT64_C(1) << bits) - 1, &v))
            diag_fail(c->d, E_NUM_RANGE, num->loc, "%s does not fit in the %u bits of its place in a data word", num->text, bits);
        for (uint32_t i = 0; num->kind == T_NUMBER && i < num->len; i++) {
            unsigned digit = (unsigned)(num->text[i] - '0');
            if (digit > 7) diag_fail(c->d, E_SYNTAX, num->loc, "%s is not octal; a number of a data word is octal unless it has a prefix, as 0d%s", num->text, num->text);
            if (v >> (bits - 3))
                diag_fail(c->d, E_NUM_RANGE, num->loc, "%s does not fit in the %u bits of its place in a data word", num->text, bits);
            v = v << 3 | digit;
        }
        word = fields == 1 ? v : word << bits | v;
    }
    return word;
}

static void check_stmt(Checker *c, const Stmt *s) {
    Symbol *sym;
    uint64_t v;
    switch (s->kind) {
    case ST_EMPTY: case ST_STOP:
        break;
    case ST_ASSIGN:
        check_ref(c, &as_assign(s)->dst, true);
        check_expr(c, &as_assign(s)->expr);
        break;
    case ST_GOTO:
        check_target(c, s);
        break;
    case ST_COND:
        check_operand(c, &as_cond(s)->lhs);
        if (as_cond(s)->relop == T_IN || as_cond(s)->relop == T_NOTIN) check_code_name(c, &as_cond(s)->rhs);
        else check_operand(c, &as_cond(s)->rhs);
        check_target(c, s);
        break;
    case ST_CONST:
        declare(c, s->name, s->name_loc, SY_CONST, false)->value = as_const(s)->value;
        break;
    case ST_CODE:
        check_name(c, s->name, s->name_loc, false);
        if (sema_code(&c->t->pub, s->name))
            diag_fail(c->d, E_DUP_NAME, s->name_loc, "code '%s' is already declared", s->name);
        map_put(c->a, &c->t->codes, s->name, c->t->codev.len);
        VEC_PUSH(c->a, c->t->codev, (CodeSym){ s->name, as_code(s)->set });
        c->t->pub.codes = c->t->codev.data;
        c->t->pub.ncodes = c->t->codev.len;
        break;
    case ST_WORD:
        check_widths(c, s, declare(c, s->name, s->name_loc, SY_WORD, false), true);
        break;
    case ST_WORDVECTOR:
    case ST_VECTOR:
        sym = declare(c, s->name, s->name_loc, s->kind == ST_VECTOR ? SY_VECTOR : SY_WORDVECTOR, false);
        check_atom(c, &as_decl(s)->length, false, &v);
        check_widths(c, s, sym, s->kind == ST_WORDVECTOR);
        break;
    case ST_PROC:
        declare(c, s->name, s->name_loc, SY_CLOSED, true)->decl = s;
        check_formals(c, s);
        check_stmts(c, &as_proc(s)->body);
        break;
    case ST_CALL:
        sym = find(c, s->name);
        if (!sym || sym->kind != SY_CLOSED)
            diag_fail(c->d, E_UNDECLARED, s->name_loc,
                      "procedure '%s' is not declared before this call, "
                      "and no selected feature or needed file provides it", s->name);
        if (as_call(s)->nargs != as_proc(sym->decl)->nformals)
            diag_fail(c->d, E_ARITY, s->name_loc, "'%s' takes %zu arguments, not %zu",
                      s->name, as_proc(sym->decl)->nformals, as_call(s)->nargs);
        for (size_t i = 0; i < as_call(s)->nargs; i++) check_operand(c, &as_call(s)->args[i]);
        break;
    case ST_MACHINE:
        if (c->next_word < c->words.len && c->words.data[c->next_word].stmt == s)
            c->words.data[c->next_word++].value = data_word(c, s);
        else if (c->machine->commands.kind == CS_DEFINED && !as_call(s)->nargs)
            diag_fail(c->d, M_COMMAND, s->loc, "'(%s)' is not a command of machine %s, and %s", as_call(s)->raw.data[0].text, c->machine->id,
                      s->label ? "its label is a jump target, so it is not a data word" : "no label makes it a data word");
        else if (c->machine->commands.kind == CS_DEFINED) {
            const Token *op = &as_call(s)->raw.data[0];
            check_command(c, s);
            if (op->kind == T_NUMBER && as_call(s)->value > 7)      /* a command the machine has, not a data word: only here is the reading in doubt */
                diag_warn(c->d, W_OCTAL, op->loc, "operation code %s is read as octal, %" PRIu64 " in decimal; write 0o%s to say so, or 0d%" PRIu64,
                          op->text, as_call(s)->value, op->text, as_call(s)->value);
        }
        else if (c->machine->commands.kind != CS_OPAQUE)
            diag_fail(c->d, M_COMMAND, s->loc, "raw machine commands are not available on this machine");
        break;
    }
}

static void check_stmts(Checker *c, const StmtVec *v) {
    for (size_t i = 0; i < v->len; i++) check_stmt(c, &v->data[i]);
}

static void register_name(Checker *c, const char *key, SrcLoc loc, SymKind kind, const Stmt *decl) {
    check_name(c, key, loc, true);
    Symbol *old = find(c, key);
    if (old) {
        clash(c, key, loc, kind, old);
        duplicate(c, key, loc, old);
    }
    add_sym(c, key, kind, loc, NULL)->decl = decl;
}

/* Marks every label that stands where a value does. */
static void mark_atom(Checker *c, const Atom *x) {
    Symbol *s = x->is_num ? NULL : find(c, x->name);
    if (s && s->kind == SY_LABEL) s->as_data = true;
}

static void mark_primary(Checker *c, const Primary *x) {
    if (x->kind != PR_REF) return;
    Symbol *s = find(c, x->name);
    if (s && s->kind == SY_LABEL) s->as_data = true;
    for (unsigned i = 0; i < x->nidx; i++) {
        mark_atom(c, &x->idx[i].a);
        if (x->idx[i].op != T_EOF) mark_atom(c, &x->idx[i].b);
    }
}

static void mark_jump(Checker *c, const Stmt *s) {
    Symbol *t = find(c, s->name);
    if (t && t->kind == SY_LABEL) t->jumped = true;
}

static void mark_uses(Checker *c, const StmtVec *v) {
    for (size_t i = 0; i < v->len; i++) {
        const Stmt *s = &v->data[i];
        switch (s->kind) {
        case ST_ASSIGN:
            mark_primary(c, &as_assign(s)->dst);
            mark_primary(c, &as_assign(s)->expr.a);
            if (as_assign(s)->expr.kind == EX_BIN || as_assign(s)->expr.kind == EX_SHIFT) mark_primary(c, &as_assign(s)->expr.b);
            break;
        case ST_GOTO: mark_jump(c, s); break;
        case ST_COND: mark_jump(c, s); mark_primary(c, &as_cond(s)->lhs); mark_primary(c, &as_cond(s)->rhs); break;
        case ST_VECTOR: case ST_WORDVECTOR: mark_atom(c, &as_decl(s)->length); break;
        case ST_CALL: case ST_MACHINE:
            for (size_t k = 0; k < as_call(s)->nargs; k++) mark_primary(c, &as_call(s)->args[k]);
            break;
        case ST_PROC: mark_uses(c, &as_proc(s)->body); break;
        default: break;
        }
    }
}

static bool numbers_only(const Stmt *s) {
    for (size_t i = 0; i < as_call(s)->raw.len; i++)
        if (as_call(s)->raw.data[i].kind != T_NUMBER && as_call(s)->raw.data[i].kind != T_RADIX && as_call(s)->raw.data[i].kind != T_COMMA) return false;
    return true;
}

/* A data block: a labelled parenthesised statement whose label is used as data or
   which holds only numbers, and the parenthesised statements directly after it.
   Values are filled in by check_stmt. */
static void find_blocks(Checker *c, const StmtVec *v) {
    bool in_block = false;
    for (size_t i = 0; i < v->len; i++) {
        const Stmt *s = &v->data[i];
        if (s->kind == ST_PROC) find_blocks(c, &as_proc(s)->body);
        if (s->kind != ST_MACHINE) { in_block = false; continue; }
        Symbol *label = s->label ? find(c, s->label) : NULL;
        bool first = !in_block && label && !label->jumped                      /* a jump target is a command */
                     && (label->as_data || numbers_only(s));
        if (!in_block && !first) continue;
        in_block = true;
        VEC_PUSH(c->a, c->words, (DataWord){ s, 0, first });
        if (label) label->data = (uint32_t)c->words.len;
    }
}

static void register_labels(Checker *c, const StmtVec *v) {
    for (size_t i = 0; i < v->len; i++) {
        const Stmt *s = &v->data[i];
        if (s->label) register_name(c, s->label, s->label_loc, SY_LABEL, s);
        if (s->kind == ST_PROC) register_labels(c, &as_proc(s)->body);
    }
}

Sema *sema_check(Arena *a, Diag *d, const Machine *machine, const Program *prog, const MacroName *macros, size_t nmacros,
                 const uint32_t *rank, size_t nrank, bool strict) {
    Table *t = arena_alloc(a, sizeof *t);
    Checker c = { .a = a, .d = d, .machine = machine, .t = t, .rank = rank, .nrank = nrank, .strict = strict };
    for (size_t i = 0; i < nmacros; i++) register_name(&c, macros[i].key, macros[i].loc, SY_OPEN, NULL);
    register_labels(&c, &prog->stmts);
    if (machine->commands.kind == CS_DEFINED) {
        mark_uses(&c, &prog->stmts);
        find_blocks(&c, &prog->stmts);
    }
    check_stmts(&c, &prog->stmts);
    t->pub.words = c.words.data;
    t->pub.nwords = c.words.len;
    return &t->pub;
}
