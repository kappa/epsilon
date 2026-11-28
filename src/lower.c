#include "lower.h"

#include <stdlib.h>
#include <string.h>

typedef struct { const char *key; uint32_t at; } Mark;      /* label or closed-procedure entry */
typedef struct { const char *key; uint32_t instr; } Fixup;  /* instruction whose target is key */

typedef struct {
    Arena *a; Diag *d; const Sema *s; const Machine *machine;
    uint32_t *layout_of;              /* by storage ordinal: layout index of a word or vector of words */
    uint64_t *text_at;                /* by string index: address of its stored text */
    uint64_t word_base;               /* address of the first data word */
    size_t next_word;                 /* the next of Sema.words to be met */
    uint64_t fixed_base;              /* address of the first cell of an addressed number, constant or code */
    struct { uint64_t *data; size_t len, cap; } fixed;   /* their values, one cell per distinct value */
    struct { Instr *data; size_t len, cap; } code;
    struct { Mark *data; size_t len, cap; } marks;
    struct { Fixup *data; size_t len, cap; } fixups;
    struct { IrProc *data; size_t len, cap; } procs;
} Lowerer;

static uint64_t addr(const Symbol *s) { return 1 + (uint64_t)s->storage; }

static const Symbol *sym(const Lowerer *l, const char *key) { return sema_lookup(l->s, key); }

/* The cell of a value name: named storage, or the data word a label stands on. */
static uint64_t cell_of(const Lowerer *l, const Symbol *s) { return s->kind == SY_LABEL ? l->word_base + s->data - 1 : addr(s); }

static Operand imm(uint64_t v) { return (Operand){ .kind = OPD_IMM, .v = v }; }
static Operand cell(uint64_t a) { return (Operand){ .kind = OPD_CELL, .v = a }; }

static IxAtom ix_atom(const Lowerer *l, const Atom *x) {
    if (x->is_num) return (IxAtom){ false, x->num };
    const Symbol *s = sym(l, x->name);
    if (s->kind == SY_CONST) return (IxAtom){ false, s->value };
    return (IxAtom){ true, cell_of(l, s) };
}

static Index index_of(const Lowerer *l, const IndexExpr *x) {
    Index ix = { ix_atom(l, &x->a), { false, 0 }, 0 };
    if (x->op != T_EOF) {
        ix.op = x->op == T_PLUS ? '+' : '-';
        ix.b = ix_atom(l, &x->b);
    }
    return ix;
}

static Operand atom_operand(const Lowerer *l, const Atom *x) {
    IxAtom v = ix_atom(l, x);
    return v.is_cell ? cell(v.v) : imm(v.v);
}

static Operand operand(const Lowerer *l, const Primary *x) {
    if (x->kind == PR_STRING) return imm(l->text_at[x->num]);
    if (x->kind == PR_NUM) return imm(x->num);
    if (x->kind == PR_CODE) return imm(sema_code(l->s, x->name)->set.lo);   /* the lower end, wildcards as zeros */
    const Symbol *s = sym(l, x->name);
    if (s->kind == SY_CONST) return imm(s->value);
    Operand o = cell(cell_of(l, s));
    if (x->nidx == 0) return o;
    o.ix = index_of(l, &x->idx[0]);
    if (s->kind == SY_WORD) {
        o.kind = OPD_SYLLABLE;
        o.layout = l->layout_of[s->storage];
    } else if (s->kind == SY_VECTOR) {
        o.kind = OPD_ELEM;
        o.layout = s->widths[0];
    } else if (x->nidx == 1) {
        o.kind = OPD_WCELL;
    } else {
        o.kind = OPD_WSYLLABLE;
        o.layout = l->layout_of[s->storage];
        o.ix2 = index_of(l, &x->idx[1]);
    }
    return o;
}

static uint32_t push(Lowerer *l, Instr in) {
    VEC_PUSH(l->a, l->code, in);
    return (uint32_t)(l->code.len - 1);
}

static void mark(Lowerer *l, const char *key, uint32_t at) { VEC_PUSH(l->a, l->marks, (Mark){ key, at }); }

/* Pushes in, whose target is resolved from key once every label is known. */
static void push_to(Lowerer *l, Instr in, const char *key) {
    VEC_PUSH(l->a, l->fixups, (Fixup){ key, push(l, in) });
}

static char bin_sub(TokKind k) {
    switch (k) {
    case T_PLUS:  return '+';
    case T_MINUS: return '-';
    case T_TIMES: return '*';
    case T_SLASH: return '/';
    case T_AND:   return '&';
    case T_OR:    return '|';
    default:      return '^';     /* T_XOR */
    }
}

static char rel_sub(TokKind k) {
    switch (k) {
    case T_LT: return '<';
    case T_GT: return '>';
    case T_EQ: return '=';
    case T_NE: return 'n';
    case T_LE: return 'l';
    default:   return 'g';        /* T_GE */
    }
}

/* The cell that holds value v, for `↑` of a number, a constant or a code: equal values share one. */
static uint64_t fixed_cell(Lowerer *l, uint64_t v) {
    size_t i = 0;
    while (i < l->fixed.len && l->fixed.data[i] != v) i++;
    if (i == l->fixed.len) VEC_PUSH(l->a, l->fixed, v);
    return l->fixed_base + i;
}

static void lower_assign(Lowerer *l, const Stmt *s) {
    const Expr *e = &as_assign(s)->expr;
    Instr in = { .loc = s->loc, .a = operand(l, &e->a) };
    switch (e->kind) {
    case EX_PRIM:  in.op = I_MOVE; break;
    case EX_ADDR:
        in.op = I_ADDR;
        if (in.a.kind == OPD_IMM) { in.op = I_MOVE; in.a = imm(fixed_cell(l, in.a.v)); }
        break;
    case EX_SHIFT: in.op = e->op == T_SHL ? I_SHL : I_SHR; in.b = operand(l, &e->b); break;
    case EX_BIN:   in.op = I_BIN; in.sub = bin_sub(e->op); in.b = operand(l, &e->b); break;
    }
    in.dst = operand(l, &as_assign(s)->dst);
    push(l, in);
}

static void lower_cond(Lowerer *l, const Stmt *s) {
    Instr in = { .loc = s->loc, .a = operand(l, &as_cond(s)->lhs) };
    if (as_cond(s)->relop == T_IN || as_cond(s)->relop == T_NOTIN) {
        in.op = I_BR_IN;
        in.sub = as_cond(s)->relop == T_NOTIN ? 'n' : 0;
        in.aux = (uint32_t)(sema_code(l->s, as_cond(s)->rhs.name) - l->s->codes);
    } else {
        in.op = I_BR;
        in.sub = rel_sub(as_cond(s)->relop);
        in.b = operand(l, &as_cond(s)->rhs);
    }
    push_to(l, in, s->name);
}

/* [SYS72] §1.6.5.3: each actual is assigned to its formal in turn, so a later
   actual that names an earlier formal sees the new value. */
static void lower_call(Lowerer *l, const Stmt *s) {
    const Stmt *proc = sym(l, s->name)->decl;
    for (size_t i = 0; i < as_call(s)->nargs; i++)
        push(l, (Instr){ .op = I_MOVE, .loc = s->loc, .dst = cell(addr(sym(l, as_proc(proc)->formals[i].name))),
                         .a = operand(l, &as_call(s)->args[i]) });
    push_to(l, (Instr){ .op = I_CALL, .loc = s->loc }, s->name);
}

static void lower_command(Lowerer *l, const Stmt *s) {
    if (as_call(s)->nargs != 3)
        diag_fail(l->d, M_COMMAND, s->loc, "raw machine commands cannot be executed by this backend");
    const Command *c = command_find(l->machine, (unsigned)as_call(s)->value);
    push(l, (Instr){ .op = I_CMD, .loc = s->loc, .aux = (uint32_t)as_call(s)->value,
                     .a = c->a1 ? operand(l, &as_call(s)->args[0]) : imm(0),
                     .b = c->a2 ? operand(l, &as_call(s)->args[1]) : imm(0),
                     .dst = c->a3 ? operand(l, &as_call(s)->args[2]) : (Operand){ .kind = OPD_NONE } });
}

static void lower_stmts(Lowerer *l, const StmtVec *v);

static void lower_stmt(Lowerer *l, const Stmt *s) {
    uint32_t jump;
    size_t proc;
    switch (s->kind) {
    case ST_EMPTY: case ST_CONST: case ST_CODE: case ST_WORD:
        break;
    case ST_MACHINE:
        if (l->next_word < l->s->nwords && l->s->words[l->next_word].stmt == s) {
            if (l->s->words[l->next_word++].first) push(l, (Instr){ .op = I_TRAP, .loc = s->loc, .aux = R_DATA_EXECUTED });
        } else {
            lower_command(l, s);
        }
        break;
    case ST_ASSIGN:
        lower_assign(l, s);
        break;
    case ST_GOTO:
        push_to(l, (Instr){ .op = I_JUMP, .loc = s->loc }, s->name);
        break;
    case ST_COND:
        lower_cond(l, s);
        break;
    case ST_STOP:
        push(l, (Instr){ .op = I_STOP, .loc = s->loc });
        break;
    case ST_VECTOR: case ST_WORDVECTOR:
        push(l, (Instr){ .op = I_ALLOC, .loc = s->loc, .dst = cell(addr(sym(l, s->name))),
                         .a = atom_operand(l, &as_decl(s)->length), .aux = s->kind == ST_VECTOR ? as_decl(s)->widths[0] : 0 });
        break;
    case ST_PROC:
        jump = push(l, (Instr){ .op = I_JUMP, .loc = s->loc });
        mark(l, s->name, jump + 1);
        proc = l->procs.len;
        VEC_PUSH(l->a, l->procs, (IrProc){ jump + 1, 0, arena_strndup(l->a, s->name, name_shown_len(s->name)) });
        lower_stmts(l, &as_proc(s)->body);
        l->procs.data[proc].end = push(l, (Instr){ .op = I_RET, .loc = s->loc });
        l->code.data[jump].target = (uint32_t)l->code.len;
        break;
    case ST_CALL:
        lower_call(l, s);
        break;
    }
}

static void lower_stmts(Lowerer *l, const StmtVec *v) {
    for (size_t i = 0; i < v->len; i++) {
        const Stmt *s = &v->data[i];
        if (s->label) mark(l, s->label, (uint32_t)l->code.len);
        lower_stmt(l, s);
    }
}

static int mark_cmp(const void *x, const void *y) {
    return strcmp(((const Mark *)x)->key, ((const Mark *)y)->key);
}

static void resolve(Lowerer *l) {
    if (!l->fixups.len) return;
    qsort(l->marks.data, l->marks.len, sizeof *l->marks.data, mark_cmp);
    for (size_t i = 0; i < l->fixups.len; i++) {
        Mark want = { l->fixups.data[i].key, 0 };
        const Mark *m = bsearch(&want, l->marks.data, l->marks.len, sizeof *l->marks.data, mark_cmp);
        l->code.data[l->fixups.data[i].instr].target = m->at;
    }
}

/* The data area, from cell static_cells+1: each string's stored text in string order
   (its length in code points, then the code points), then the data words in source order.
   The cells of addressed numbers, constants and codes follow; finish_data adds them. */
static void lay_out_data(Lowerer *l, IrProgram *p, const Program *prog) {
    size_t n = prog->strings.len;
    l->text_at = arena_alloc(l->a, (n ? n : 1) * sizeof *l->text_at);
    p->ndata = 0;
    for (size_t i = 0; i < n; i++)
        p->ndata += 1 + utf8_count(prog->strings.data[i], strlen(prog->strings.data[i]));
    l->word_base = p->static_cells + 1 + p->ndata;
    p->ndata += l->s->nwords;
    p->data = arena_alloc(l->a, (p->ndata ? p->ndata : 1) * sizeof *p->data);
    uint64_t *w = p->data;
    for (size_t i = 0; i < n; i++) {
        const char *c = prog->strings.data[i], *end = c + strlen(c);
        uint64_t *len = w++;
        l->text_at[i] = p->static_cells + 1 + (uint64_t)(len - p->data);
        uint32_t cp;
        for (int k; (k = utf8_decode(c, end, &cp)) > 0; c += k) *w++ = cp;
        *len = (uint64_t)(w - len - 1);
    }
    for (size_t i = 0; i < l->s->nwords; i++) *w++ = l->s->words[i].value;
    l->fixed_base = p->static_cells + 1 + p->ndata;
}

static void finish_data(Lowerer *l, IrProgram *p) {
    if (!l->fixed.len) return;
    uint64_t *all = arena_alloc(l->a, (p->ndata + l->fixed.len) * sizeof *all);
    if (p->ndata) memcpy(all, p->data, p->ndata * sizeof *all);
    memcpy(all + p->ndata, l->fixed.data, l->fixed.len * sizeof *all);
    p->data = all;
    p->ndata += l->fixed.len;
}


/* Named storage in address order, and one layout per word or vector of words in declaration order. */
static void lower_storage(Lowerer *l, IrProgram *p, unsigned word_bits) {
    const Sema *s = l->s;
    p->syms = arena_alloc(l->a, (s->nstorage ? s->nstorage : 1) * sizeof *p->syms);
    p->nsyms = s->nstorage;
    p->layouts = arena_alloc(l->a, (s->nstorage ? s->nstorage : 1) * sizeof *p->layouts);
    l->layout_of = arena_alloc(l->a, (s->nstorage ? s->nstorage : 1) * sizeof *l->layout_of);
    for (size_t i = 0; i < s->nsyms; i++) {
        const Symbol *y = s->syms[i];
        if (!symkind_has_storage(y->kind)) continue;
        size_t shown = name_shown_len(y->key);
        p->syms[y->storage] = (IrSym){ arena_strndup(l->a, y->key, shown), addr(y), y->key[shown] != '\0' };
        if (y->kind != SY_WORD && y->kind != SY_WORDVECTOR) continue;
        Layout *lay = &p->layouts[p->nlayouts];
        unsigned sum = 0;
        lay->nsyllables = y->nwidths;
        for (unsigned j = 0; j < y->nwidths; j++) {
            sum += y->widths[j];
            lay->shift[j] = (uint8_t)(word_bits - sum);
            lay->width[j] = (uint8_t)y->widths[j];
        }
        l->layout_of[y->storage] = (uint32_t)p->nlayouts++;
    }
}

static void copy_tables(Arena *a, const Diag *d, const Sema *s, IrProgram *p) {
    p->ncodesets = s->ncodes;
    p->codesets = arena_alloc(a, (s->ncodes ? s->ncodes : 1) * sizeof *p->codesets);
    for (size_t i = 0; i < s->ncodes; i++) {
        const CodeSet *c = &s->codes[i].set;
        p->codesets[i] = (IrCodeSet){ c->nbits, c->mask, c->lo, c->hi };
    }
    p->nexps = d->exps.len;
    p->exps = arena_alloc(a, (d->exps.len ? d->exps.len : 1) * sizeof *p->exps);
    for (size_t i = 0; i < d->exps.len; i++) {
        const Expansion *e = &d->exps.data[i];
        p->exps[i] = (Expansion){ e->call, e->macro ? arena_strndup(a, e->macro, strlen(e->macro)) : NULL, e->construct };
    }
}

IrProgram *lower(Arena *a, Diag *d, const Config *c, const Program *prog, const Sema *s) {
    const Machine *machine = c->machine;
    if (!c->has_backend)
        diag_fail(d, M_NO_BACKEND, (SrcLoc){ 1, 1, 0, 0 },
                  "machine '%s' is check-only; it has no backend to run the program", machine->id);
    IrProgram *p = arena_alloc(a, sizeof *p);
    p->machine_id = machine->id;
    p->word_bits = machine->word_bits;
    p->arith_bits = machine->arith_bits;
    p->nfeatures = c->nfeatures;
    p->features = arena_alloc(a, (c->nfeatures ? c->nfeatures : 1) * sizeof *p->features);
    for (size_t i = 0; i < c->nfeatures; i++) {
        p->features[i] = feature_id(a, c->features[i]);
    }
    Lowerer l = { .a = a, .d = d, .s = s, .machine = machine };
    lower_storage(&l, p, machine->word_bits);
    p->static_cells = s->nstorage;
    lay_out_data(&l, p, prog);
    lower_stmts(&l, &prog->stmts);
    finish_data(&l, p);
    push(&l, (Instr){ .op = I_TRAP, .loc = prog->end_loc, .aux = R_FELL_OFF_END });
    resolve(&l);
    p->instrs = l.code.data;
    p->ninstrs = l.code.len;
    p->procs = l.procs.data;
    p->nprocs = l.procs.len;
    copy_tables(a, d, s, p);
    return p;
}
