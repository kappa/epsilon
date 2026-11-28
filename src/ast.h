#ifndef EPSILON_AST_H
#define EPSILON_AST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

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
typedef struct { Primary dst; Expr expr; } StmtAssign;                          /* ST_ASSIGN */
typedef struct { Primary lhs, rhs; TokKind relop; } StmtCond;                   /* ST_COND; for T_IN/T_NOTIN rhs.kind == PR_CODE */
typedef struct { uint64_t value; } StmtConst;                                   /* ST_CONST */
typedef struct { CodeSet set; } StmtCode;                                       /* ST_CODE */
typedef struct { unsigned nwidths; unsigned *widths; Atom length; } StmtDecl;   /* ST_WORD, ST_WORDVECTOR: syllables; ST_VECTOR: widths[0] = element
                                                                                   width. length: ST_VECTOR, ST_WORDVECTOR */
typedef struct { Atom *formals; size_t nformals; StmtVec body; } StmtProc;      /* ST_PROC (closed only) */
typedef struct { Primary *args; size_t nargs;                                   /* ST_CALL; ST_MACHINE (defined set): a1, a2, a3, or none for `(n)` */
                 uint64_t value; TokenVec raw; } StmtCall;                      /* ST_MACHINE: operation code; tokens between the parentheses, no T_EOF */

/* What every kind has, and one variant. ST_EMPTY, ST_GOTO and ST_STOP have no variant.
   Read and write a variant only through the as_… macros below: a union does not know
   which member it holds, and they check. */
struct Stmt {
    StmtKind kind; const char *label, *name;     /* label NULL if none; name: declared name, call target, jump target (ST_GOTO, ST_COND) */
    SrcLoc loc, label_loc, name_loc;             /* name_loc: also the operation code of ST_MACHINE (defined set) */
    union { StmtAssign assign; StmtCond cond; StmtConst constant; StmtCode code;
            StmtDecl decl; StmtProc proc; StmtCall call; } u;
};
_Static_assert(sizeof(Stmt) <= 256, "a statement is the bulk of the translator's memory: keep it small");

_Noreturn void ast_wrong_kind(StmtKind got, unsigned wanted);   /* parser.c: says both and aborts */
static inline void stmt_check(const Stmt *s, unsigned wanted) { if (!(wanted >> s->kind & 1u)) ast_wrong_kind(s->kind, wanted); }
/* Gives the statement its kind and an empty variant; the parser calls it before filling one. */
static inline void stmt_begin(Stmt *s, StmtKind kind) { s->kind = kind; memset(&s->u, 0, sizeof s->u); }
#define STMT_AS(s, kinds, member) (stmt_check((s), (kinds)), &(s)->u.member)   /* const if s is */
#define as_assign(s) STMT_AS(s, 1u << ST_ASSIGN, assign)
#define as_cond(s)   STMT_AS(s, 1u << ST_COND, cond)
#define as_const(s)  STMT_AS(s, 1u << ST_CONST, constant)
#define as_code(s)   STMT_AS(s, 1u << ST_CODE, code)
#define as_decl(s)   STMT_AS(s, 1u << ST_WORD | 1u << ST_VECTOR | 1u << ST_WORDVECTOR, decl)
#define as_proc(s)   STMT_AS(s, 1u << ST_PROC, proc)
#define as_call(s)   STMT_AS(s, 1u << ST_CALL | 1u << ST_MACHINE, call)

typedef struct {
    StmtVec stmts; SrcLoc end_loc;                       /* end_loc: the final `конец` */
    struct { const char **data; size_t len, cap; } strings;   /* raw UTF-8 text of each string, in parse order */
} Program;

/* LS App. A. Fails through diag_fail; strict rejects `*` as `×`. */
Program *parse(Arena *, Diag *, const Machine *, TokenVec, bool strict);

#endif
