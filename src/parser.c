#include "ast.h"

#include <inttypes.h>
#include <limits.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

enum { CLOSED_NESTING_MAX = 256,     /* same as open-procedure nesting; bounds the recursion of every stage */
       STATEMENTS_MAX = 100000 };    /* what the translator's memory allows; see docs/translator.md, "Limits" */

typedef struct {
    Arena *a; Diag *d; const Machine *machine; bool strict;
    TokenVec toks; size_t i;          /* toks.data[i] is the current token; never moves past T_EOF */
    uint64_t max;                     /* largest word value */
    unsigned closed_depth;            /* closed-procedure declarations currently open */
    unsigned nstmts;                  /* statements and declared items so far, bodies of procedures included */
    unsigned widths[SYLLABLES_MAX];   /* the widths of the declaration being read, before keep_widths */
    Program *prog;
} Parser;

static Token *cur(Parser *p) { return &p->toks.data[p->i]; }
static TokKind ahead(Parser *p) { return cur(p)->kind == T_EOF ? T_EOF : p->toks.data[p->i + 1].kind; }

static Token *next(Parser *p) {
    Token *t = cur(p);
    if (t->kind != T_EOF) p->i++;
    return t;
}

static bool accept(Parser *p, TokKind k) {
    if (cur(p)->kind != k) return false;
    next(p);
    return true;
}

static _Noreturn void syntax(Parser *p, const char *expected) {
    Token *t = cur(p);
    if (t->kind == T_EOF) diag_fail(p->d, E_SYNTAX, t->loc, "expected %s, found end of file", expected);
    if (t->kind == T_STRING) diag_fail(p->d, E_SYNTAX, t->loc, "expected %s, found \"%s\"", expected, t->text);
    if (t->kind >= T_BEGIN && t->kind <= T_OPEN && p->i > 0 && p->toks.data[p->i - 1].kind == T_NAME)
        diag_fail(p->d, E_SYNTAX, t->loc, "expected %s, found '%s'; if it was meant as part of the name '%s', a name cannot contain the keyword '%s'",
                  expected, t->text, p->toks.data[p->i - 1].text, t->text);
    diag_fail(p->d, E_SYNTAX, t->loc, "expected %s, found '%s'", expected, t->text);
}

static Token *expect(Parser *p, TokKind k, const char *expected) {
    if (cur(p)->kind != k) syntax(p, expected);
    return next(p);
}

static bool is_program_name(TokKind k) { return k == T_NAME || k == T_PNAME; }

static Token *expect_program_name(Parser *p) {
    if (!is_program_name(cur(p)->kind)) syntax(p, "a program name");
    return next(p);
}

static const char *key(Parser *p, const Token *t) { return name_key(p->a, p->machine, t->text, t->len, t->loc.file); }

static bool is_number(TokKind k) { return k == T_NUMBER || k == T_RADIX; }

/* LS §3.4: a decimal literal, or ours with a radix prefix, whose digits the lexer has checked; it must fit in a word. */
static uint64_t number(Parser *p, const Token *t) {
    uint64_t v = 0;
    bool fits = t->kind != T_RADIX || radix_value(t, p->max, &v);
    for (uint32_t i = 0; fits && t->kind == T_NUMBER && i < t->len; i++) {
        unsigned digit = (unsigned)(t->text[i] - '0');
        fits = v <= (p->max - digit) / 10;
        v = v * 10 + digit;
    }
    if (!fits)
        diag_fail(p->d, E_NUM_RANGE, t->loc, "number %s is larger than the largest %u-bit word, %" PRIu64,
                  t->text, p->machine->word_bits, p->max);
    return v;
}

static Token *expect_number(Parser *p, const char *expected) {
    if (!is_number(cur(p)->kind)) syntax(p, expected);
    return next(p);
}

static Atom parse_atom(Parser *p) {
    Token *t = cur(p);
    if (is_number(t->kind)) { next(p); return (Atom){ true, number(p, t), NULL, t->loc }; }
    if (t->kind == T_NAME) { next(p); return (Atom){ false, 0, key(p, t), t->loc }; }
    syntax(p, "a number or value name");
}

static IndexExpr parse_index(Parser *p) {
    IndexExpr x = { parse_atom(p), { 0 }, T_EOF };
    if (cur(p)->kind == T_PLUS || cur(p)->kind == T_MINUS) {
        x.op = next(p)->kind;
        x.b = parse_atom(p);
    }
    return x;
}

static bool starts_primary(TokKind k) { return is_number(k) || k == T_QUOTED || k == T_NAME || k == T_STRING; }

static Primary parse_primary(Parser *p) {
    Token *t = cur(p);
    Primary x = { .loc = t->loc };
    if (!starts_primary(t->kind)) syntax(p, "a number, code name or value name");
    next(p);
    if (is_number(t->kind)) { x.kind = PR_NUM; x.num = number(p, t); return x; }
    if (t->kind == T_STRING) {
        x.kind = PR_STRING;
        x.num = p->prog->strings.len;
        VEC_PUSH(p->a, p->prog->strings, t->text);
        return x;
    }
    x.kind = t->kind == T_QUOTED ? PR_CODE : PR_REF;
    x.name = key(p, t);
    if (x.kind == PR_REF && accept(p, T_LBRACK)) {
        IndexExpr two[2];
        two[x.nidx++] = parse_index(p);
        if (accept(p, T_COMMA)) two[x.nidx++] = parse_index(p);
        expect(p, T_RBRACK, "',' or ']'");
        x.idx = arena_alloc(p->a, x.nidx * sizeof *x.idx);
        memcpy(x.idx, two, x.nidx * sizeof *x.idx);
    }
    return x;
}

static bool is_times(Parser *p) { return cur(p)->kind == T_TIMES || (cur(p)->kind == T_STAR && !p->strict); }

/* App. A `expression`: exactly one of its five alternatives. */
static Expr parse_expr(Parser *p) {
    Expr e = { .kind = EX_PRIM, .op = T_EOF };
    if (cur(p)->kind == T_UP) {
        next(p);
        e.kind = EX_ADDR;
        e.op = T_UP;
        e.a = parse_primary(p);
        return e;
    }
    e.a = parse_primary(p);
    TokKind k = cur(p)->kind;
    if (is_times(p) || k == T_PLUS || k == T_MINUS || k == T_SLASH || k == T_AND || k == T_OR || k == T_XOR) {
        next(p);
        e.kind = EX_BIN;
        e.op = k == T_STAR ? T_TIMES : k;
        e.b = parse_primary(p);
    } else if (k == T_SHL || k == T_SHR) {
        next(p);
        e.kind = EX_SHIFT;
        e.op = k;
        if (!starts_primary(cur(p)->kind) || cur(p)->kind == T_STRING) syntax(p, "a shift count");
        e.b = parse_primary(p);
    }
    return e;
}

void ast_wrong_kind(StmtKind got, unsigned wanted) {
    fprintf(stderr, "epsilon: internal error: a statement of kind %d was read as one of the kinds in set %#x\n", (int)got, wanted);
    abort();
}

static bool is_relop(TokKind k) {
    return k == T_LT || k == T_LE || k == T_GT || k == T_GE || k == T_EQ || k == T_NE || k == T_IN || k == T_NOTIN;
}

/* Optional `( primary {, primary} )` after a call target. A call has parentheses
   exactly when it has actuals ([SYS72] §1.6.5.1). */
static void parse_call_args(Parser *p, Stmt *s) {
    stmt_begin(s, ST_CALL);
    if (!accept(p, T_LPAREN)) return;
    struct { Primary *data; size_t len, cap; } args = { 0 };
    if (cur(p)->kind == T_RPAREN)
        diag_fail(p->d, E_SYNTAX, cur(p)->loc, "empty parentheses; a call with no actuals is written without them");
    do VEC_PUSH(p->a, args, parse_primary(p)); while (accept(p, T_COMMA));
    expect(p, T_RPAREN, "',' or ')'");
    as_call(s)->args = args.data;
    as_call(s)->nargs = args.len;
}

/* Assignment, conditional or call starting with a primary. */
static void parse_simple(Parser *p, Stmt *s) {
    if (!starts_primary(cur(p)->kind)) syntax(p, "a statement");
    Primary a = parse_primary(p);
    TokKind k = cur(p)->kind;
    if (k == T_ASSIGN) {
        if (a.kind != PR_REF) diag_fail(p->d, E_SYNTAX, a.loc, "the destination of ':=' must be a value name");
        next(p);
        stmt_begin(s, ST_ASSIGN);
        as_assign(s)->dst = a;
        as_assign(s)->expr = parse_expr(p);
    } else if (is_relop(k)) {
        next(p);
        stmt_begin(s, ST_COND);
        as_cond(s)->lhs = a;
        as_cond(s)->relop = k;
        if ((k == T_IN || k == T_NOTIN) && cur(p)->kind != T_QUOTED) syntax(p, "a quoted code name");
        as_cond(s)->rhs = parse_primary(p);
        expect(p, T_QUESTION, "'?'");
        expect(p, T_YES, "'да'");
        Token *target = expect_program_name(p);
        s->name = key(p, target);
        s->name_loc = target->loc;
    } else if (k == T_LPAREN || k == T_SEMI || k == T_END) {
        if (a.kind != PR_REF || a.nidx) diag_fail(p->d, E_SYNTAX, a.loc, "a procedure call needs a bare program name");
        s->name = a.name;
        s->name_loc = a.loc;
        parse_call_args(p, s);
    } else {
        syntax(p, "':=', a relation, '(' or ';'");
    }
}

static void add_width(Parser *p, Stmt *s, const Token *t) {
    uint64_t w = number(p, t);
    if (as_decl(s)->nwidths == SYLLABLES_MAX) diag_fail(p->d, E_WIDTH, t->loc, "more than %u syllables", (unsigned)SYLLABLES_MAX);
    if (w > UINT_MAX) diag_fail(p->d, E_WIDTH, t->loc, "width %s is too large", t->text);
    p->widths[as_decl(s)->nwidths++] = (unsigned)w;
}

/* The widths read by add_width go from the parser's own array into the arena, at their number. */
static void keep_widths(Parser *p, Stmt *s) {
    StmtDecl *d = as_decl(s);
    d->widths = arena_alloc(p->a, d->nwidths * sizeof *d->widths);
    memcpy(d->widths, p->widths, d->nwidths * sizeof *d->widths);
}

/* Appends one bit to *v, failing with E_WIDTH once the value needs more than word_bits bits. */
static void push_bits(Parser *p, uint64_t *v, unsigned shift, unsigned bits, const Token *t) {
    if (*v > p->max >> shift)
        diag_fail(p->d, E_WIDTH, t->loc, "constant needs more than %u bits", p->machine->word_bits);
    *v = *v << shift | bits;
}

/* LS §3.4: consecutive binary numbers, or one quoted octal body; ours: one number with a radix prefix. */
static uint64_t parse_const_bits(Parser *p) {
    uint64_t v = 0;
    Token *t = cur(p);
    if (t->kind == T_RADIX) { next(p); return number(p, t); }
    if (t->kind == T_QUOTED) {
        next(p);
        if (t->len == 0 || t->text[0] == ' ')
            diag_fail(p->d, E_BAD_BITS, t->loc, "quoted octal constant must start with an octal digit");
        for (uint32_t i = 0; i < t->len; i++) {
            char c = t->text[i];
            if (c == ' ') continue;
            if (c < '0' || c > '7')
                diag_fail(p->d, E_BAD_BITS, t->loc, "'%c' is not an octal digit in quoted constant '%s'", c, t->text);
            push_bits(p, &v, 3, (unsigned)(c - '0'), t);
        }
        return v;
    }
    if (t->kind != T_NUMBER) syntax(p, "binary digits, a quoted octal constant or a number with a prefix");
    for (; t->kind == T_NUMBER; t = cur(p)) {
        for (uint32_t i = 0; i < t->len; i++) {
            if (t->text[i] != '0' && t->text[i] != '1')
                diag_fail(p->d, E_BAD_BITS, t->loc, "constant bits are binary; write octal in quotes, e.g. '23'");
            push_bits(p, &v, 1, (unsigned)(t->text[i] - '0'), t);
        }
        next(p);
    }
    return v;
}

typedef struct { unsigned nbits; uint64_t mask, bits; SrcLoc loc; bool number; } Pattern;   /* number: written 0o, 0d or 0x; a whole word */

/* LS §4.3: consecutive binary numbers and `*` wildcards. Ours: the binary digits may begin with 0b,
   and a pattern without `*` may be one number with another prefix. */
static Pattern parse_pattern(Parser *p) {
    Pattern pt = { .loc = cur(p)->loc };
    Token *t = cur(p);
    uint32_t prefix = t->kind == T_RADIX ? 2 : 0;
    if (prefix && t->text[1] != 'b') {
        next(p);
        if (cur(p)->kind == T_STAR)
            diag_fail(p->d, E_BAD_BITS, cur(p)->loc, "a code pattern with '*' is written in binary, with no prefix or with 0b");
        return (Pattern){ p->machine->word_bits, p->max, number(p, t), t->loc, true };
    }
    for (; t->kind == T_NUMBER || t->kind == T_STAR || prefix; t = cur(p), prefix = 0) {
        for (uint32_t i = prefix; i < t->len; i++) {
            char c = t->text[i];
            if (c != '0' && c != '1' && c != '*')
                diag_fail(p->d, E_BAD_BITS, t->loc, "code pattern bits are binary: 0, 1 or *");
            if (pt.nbits == p->machine->word_bits)
                diag_fail(p->d, E_WIDTH, t->loc, "code pattern is longer than the %u-bit word", p->machine->word_bits);
            pt.nbits++;
            pt.mask = pt.mask << 1 | (c != '*');
            pt.bits = pt.bits << 1 | (c == '1');
        }
        next(p);
    }
    if (pt.nbits == 0) syntax(p, "a code pattern");
    return pt;
}

static void parse_code_tail(Parser *p, Stmt *s) {
    Pattern lo = parse_pattern(p), hi = lo;
    bool range = accept(p, T_COLON);
    if (range) {
        hi = parse_pattern(p);
        if (lo.number != hi.number) {                 /* one endpoint is a number: the other is read as one too */
            Pattern *bin = lo.number ? &hi : &lo;
            if (bin->mask != ((uint64_t)1 << bin->nbits) - 1)
                diag_fail(p->d, E_BAD_BITS, bin->loc, "a code pattern with '*' is written in binary at both ends of its range");
            bin->nbits = p->machine->word_bits;
            bin->mask = p->max;
        }
        if (hi.nbits != lo.nbits)
            diag_fail(p->d, E_CODE_RANGE, hi.loc, "range endpoints have %u and %u bits", lo.nbits, hi.nbits);
        if (hi.mask != lo.mask)
            diag_fail(p->d, E_CODE_RANGE, hi.loc, "range endpoints have '*' in different positions");
        if (lo.bits > hi.bits)
            diag_fail(p->d, E_CODE_RANGE, hi.loc, "range low endpoint is above the high endpoint");
    }
    uint64_t all = lo.nbits == 64 ? UINT64_MAX : ((uint64_t)1 << lo.nbits) - 1;
    as_code(s)->set = (CodeSet){ lo.nbits, lo.mask, lo.bits, hi.bits, !range && lo.mask == all };
}

/* `[ length × width {: width} ]`; more than one width only for a vector of words. */
static void parse_vector_shape(Parser *p, Stmt *s, bool words) {
    expect(p, T_LBRACK, "'['");
    as_decl(s)->length = parse_atom(p);
    if (!is_times(p)) syntax(p, "'×'");
    next(p);
    do add_width(p, s, expect_number(p, "an element width"));
    while (words && accept(p, T_COLON));
    expect(p, T_RBRACK, words ? "':' or ']'" : "']'");
    keep_widths(p, s);
}

static void count_statement(Parser *p, const Stmt *s) {
    if (++p->nstmts > STATEMENTS_MAX)
        diag_fail(p->d, E_STATEMENTS, s->loc, "the program has more than %u statements", (unsigned)STATEMENTS_MAX);
}

static void parse_tail(Parser *p, Stmt *s, TokKind declarator, bool words) {
    Token *name = declarator == T_CODE ? expect(p, T_QUOTED, "a quoted code name")
                                      : expect(p, T_NAME, "a value name");
    s->name = key(p, name);
    s->name_loc = name->loc;
    switch (declarator) {
    case T_CONST:
        stmt_begin(s, ST_CONST);
        expect(p, T_EQ, "'='");
        as_const(s)->value = parse_const_bits(p);
        break;
    case T_CODE:
        stmt_begin(s, ST_CODE);
        expect(p, T_EQ, "'='");
        parse_code_tail(p, s);
        break;
    case T_WORD:
        stmt_begin(s, ST_WORD);
        expect(p, T_LBRACK, "'['");
        do add_width(p, s, expect_number(p, "a syllable width"));
        while (accept(p, T_COLON));
        expect(p, T_RBRACK, "':' or ']'");
        keep_widths(p, s);
        break;
    default:
        stmt_begin(s, words ? ST_WORDVECTOR : ST_VECTOR);
        parse_vector_shape(p, s, words);
        break;
    }
}

/* A declarator with one or more comma-separated tails, one Stmt each; the label goes on the first. */
static void parse_declarations(Parser *p, StmtVec *out, Stmt first) {
    Token *d = next(p);
    bool words = d->kind == T_VECTOR && accept(p, T_WORDS_OF);
    Stmt s = first;
    for (;;) {
        parse_tail(p, &s, d->kind, words);
        count_statement(p, &s);
        VEC_PUSH(p->a, *out, s);
        if (!accept(p, T_COMMA)) return;
        s = (Stmt){ .loc = d->loc };
    }
}

static void parse_stmts(Parser *p, StmtVec *out);

/* LS §7.8; the annotation was removed by the lexer. */
static void parse_closed(Parser *p, Stmt *s) {
    Token *closed = next(p);
    if (++p->closed_depth > CLOSED_NESTING_MAX)
        diag_fail(p->d, E_NESTING, closed->loc, "closed procedure declarations nested deeper than %u levels",
                  (unsigned)CLOSED_NESTING_MAX);
    expect(p, T_PROC, "'процедура'");
    Token *name = expect_program_name(p);
    stmt_begin(s, ST_PROC);
    s->name = key(p, name);
    s->name_loc = name->loc;
    if (accept(p, T_LPAREN)) {
        struct { Atom *data; size_t len, cap; } formals = { 0 };
        do {
            Token *f = expect(p, T_NAME, "a value name as a formal parameter");
            VEC_PUSH(p->a, formals, (Atom){ false, 0, key(p, f), f->loc });
        } while (accept(p, T_COMMA));
        expect(p, T_RPAREN, "',' or ')'");
        as_proc(s)->formals = formals.data;
        as_proc(s)->nformals = formals.len;
    }
    expect(p, T_SEMI, "';'");
    expect(p, T_BEGIN, "'начало'");
    parse_stmts(p, &as_proc(s)->body);
    expect(p, T_END, "';' or 'конец'");
    p->closed_depth--;
}

/* LS §7.11: the tokens up to the matching `)`, kept unparsed. */
static void parse_raw_command(Parser *p, Stmt *s) {
    Token *open = next(p);
    size_t start = p->i;
    for (unsigned depth = 1;; next(p)) {
        TokKind k = cur(p)->kind;
        if (k == T_EOF)
            diag_fail(p->d, E_SYNTAX, open->loc, "machine command '(' is not closed");
        if (k == T_LPAREN) depth++;
        if (k == T_RPAREN && --depth == 0) break;
    }
    as_call(s)->raw = (TokenVec){ &p->toks.data[start], p->i - start, p->i - start };
    next(p);
}

/* docs/machines.md, "The four-field form": `( op , a1 , a2 , a3 )`, op in octal unless it has a prefix. */
static void parse_command(Parser *p, Stmt *s) {
    next(p);
    Token *op = cur(p);
    if (!is_number(op->kind)) syntax(p, "an operation code");
    s->name_loc = op->loc;
    if (op->kind == T_RADIX) as_call(s)->value = number(p, op);
    for (uint32_t i = 0; op->kind == T_NUMBER && i < op->len; i++) {
        unsigned digit = (unsigned)(op->text[i] - '0');
        if (digit > 7) diag_fail(p->d, E_SYNTAX, op->loc, "operation code %s is not octal", op->text);
        if (as_call(s)->value > (p->max - digit) / 8)
            diag_fail(p->d, E_NUM_RANGE, op->loc, "operation code %s is larger than the largest %u-bit word",
                      op->text, p->machine->word_bits);
        as_call(s)->value = as_call(s)->value * 8 + digit;
    }
    next(p);
    as_call(s)->nargs = 3;
    as_call(s)->args = arena_alloc(p->a, 3 * sizeof *as_call(s)->args);
    for (size_t i = 0; i < 3; i++) {
        expect(p, T_COMMA, "','");
        as_call(s)->args[i] = parse_primary(p);
    }
    expect(p, T_RPAREN, "')' after the third field");
}

/* A defined set: the four-field form, or the one-field form `(n)` of a data word
   (docs/fesm.md, "Data words"). Sema decides which statements are data. */
static void parse_machine(Parser *p, Stmt *s) {
    stmt_begin(s, ST_MACHINE);
    if (p->machine->commands.kind != CS_DEFINED) { parse_raw_command(p, s); return; }
    size_t start = p->i + 1;
    if (is_number(ahead(p)) && p->toks.data[start + 1].kind == T_RPAREN) {
        next(p); next(p); next(p);
    } else {
        parse_command(p, s);
    }
    as_call(s)->raw = (TokenVec){ &p->toks.data[start], p->i - 1 - start, p->i - 1 - start };
}

static void parse_statement(Parser *p, StmtVec *out) {
    Stmt s = { 0 };
    if (is_program_name(cur(p)->kind) && ahead(p) == T_COLON) {
        Token *label = next(p);
        next(p);
        s.label = key(p, label);
        s.label_loc = label->loc;
    }
    Token *t = cur(p);
    s.loc = t->loc;
    switch (t->kind) {
    case T_SEMI: case T_END:
        stmt_begin(&s, ST_EMPTY);
        break;
    case T_GOTO: {
        next(p);
        Token *target = expect_program_name(p);
        stmt_begin(&s, ST_GOTO);
        s.name = key(p, target);
        s.name_loc = target->loc;
        break;
    }
    case T_STOP:
        next(p);
        stmt_begin(&s, ST_STOP);
        break;
    case T_CONST: case T_CODE: case T_WORD: case T_VECTOR:
        parse_declarations(p, out, s);
        return;
    case T_CLOSED:
        parse_closed(p, &s);
        break;
    case T_LPAREN:
        parse_machine(p, &s);
        break;
    case T_PNAME:
        next(p);
        s.name = key(p, t);
        s.name_loc = t->loc;
        parse_call_args(p, &s);
        break;
    default:
        parse_simple(p, &s);
        break;
    }
    count_statement(p, &s);
    VEC_PUSH(p->a, *out, s);
}

/* App. A `statementList`: every slot between separators is a statement, possibly empty. */
static void parse_stmts(Parser *p, StmtVec *out) {
    do parse_statement(p, out); while (accept(p, T_SEMI));
}

Program *parse(Arena *a, Diag *d, const Machine *machine, TokenVec toks, bool strict) {
    Program *prog = arena_alloc(a, sizeof *prog);
    Parser p = { .a = a, .d = d, .machine = machine, .strict = strict, .toks = toks,
                 .max = machine->word_bits >= 64 ? UINT64_MAX : ((uint64_t)1 << machine->word_bits) - 1, .prog = prog };
    expect(&p, T_BEGIN, "'начало'");
    parse_stmts(&p, &prog->stmts);
    prog->end_loc = expect(&p, T_END, "';' or 'конец'")->loc;
    expect(&p, T_STAR, "'*' after the final 'конец'");
    if (cur(&p)->kind != T_EOF)
        diag_fail(d, E_TRAILING, cur(&p)->loc, "text after 'конец*': '%s'", cur(&p)->text);
    return prog;
}
