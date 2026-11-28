#ifndef EPSILON_AST_H
#define EPSILON_AST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "util.h"
#include "diag.h"
#include "machine.h"
#include "token.h"

/* Every name is a name_key result; compare with strcmp. Locations are copied
   whole from tokens, so they keep their expansion index. */
typedef struct { bool is_num; uint64_t num; const char *name; SrcLoc loc; } Atom;
typedef struct { Atom a, b; TokKind op; } IndexExpr;            /* op: T_EOF (a only), T_PLUS, T_MINUS */
typedef enum { PR_NUM, PR_CODE, PR_REF, PR_STRING } PrimKind;
typedef struct { PrimKind kind; unsigned nidx;                   /* nidx: how many subscripts, 0 to 2 */
                 uint64_t num; const char *name;                 /* PR_CODE: code-name key; PR_STRING: num indexes Program.strings */
                 IndexExpr *idx; SrcLoc loc; } Primary;          /* idx: the nidx subscripts, in the arena; NULL when there are none */
_Static_assert(sizeof(Primary) <= 48, "an operand is in every statement: keep it small");
typedef enum { EX_PRIM, EX_BIN, EX_SHIFT, EX_ADDR } ExprKind;
typedef struct { ExprKind kind; TokKind op; Primary a, b; } Expr;  /* EX_BIN: a op b; EX_SHIFT: a shifted by b; EX_ADDR: a */
typedef struct { unsigned nbits; uint64_t mask, lo, hi; bool simple; } CodeSet;    /* mask: 1 = compared bit; lo, hi already masked */
typedef enum { ST_EMPTY, ST_ASSIGN, ST_GOTO, ST_COND, ST_STOP, ST_CONST, ST_CODE,
               ST_WORD, ST_VECTOR, ST_WORDVECTOR, ST_PROC, ST_CALL, ST_MACHINE } StmtKind;
typedef struct Stmt Stmt;
typedef struct { Stmt *data; size_t len, cap; } StmtVec;
struct Stmt {
    StmtKind kind; const char *label; SrcLoc loc, label_loc;     /* label NULL if none */
    const char *name; SrcLoc name_loc;       /* declared name, call target, jump target (ST_GOTO, ST_COND); name_loc: ST_MACHINE (defined set) operation code */
    Primary dst; Expr expr;                  /* ST_ASSIGN */
    Primary lhs, rhs; TokKind relop;         /* ST_COND; for T_IN/T_NOTIN rhs.kind == PR_CODE */
    uint64_t value;                          /* ST_CONST; ST_MACHINE (defined set): operation code */
    CodeSet code;                            /* ST_CODE */
    unsigned nwidths, widths[SYLLABLES_MAX];            /* ST_WORD, ST_WORDVECTOR syllables; ST_VECTOR: widths[0] = element width */
    Atom length;                             /* ST_VECTOR, ST_WORDVECTOR */
    Atom *formals; size_t nformals; StmtVec body;   /* ST_PROC (closed only) */
    Primary *args; size_t nargs;             /* ST_CALL; ST_MACHINE (defined set): a1, a2, a3, or none for the one-field form `(n)` */
    TokenVec raw;                            /* ST_MACHINE: tokens between the parentheses, no T_EOF */
};
typedef struct {
    StmtVec stmts; SrcLoc end_loc;                       /* end_loc: the final `конец` */
    struct { const char **data; size_t len, cap; } strings;   /* raw UTF-8 text of each string, in parse order */
} Program;

/* LS App. A. Fails through diag_fail; strict rejects `*` as `×`. */
Program *parse(Arena *, Diag *, const Machine *, TokenVec, bool strict);

#endif
