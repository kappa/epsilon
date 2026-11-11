#ifndef EPSILON_IR_H
#define EPSILON_IR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "util.h"
#include "diag.h"
#include "profile.h"
#include "ast.h"
#include "sema.h"

/* The backend-neutral program. Nothing in an IrProgram points into the AST,
   Sema or Diag; everything it holds lives in the arena passed to lower. */

typedef struct { bool is_cell; uint64_t v; } IxAtom;              /* literal, or static address whose cell is read */
typedef struct { IxAtom a, b; char op; } Index;                   /* op: 0 (a only), '+', '-' */
typedef enum { OPD_NONE, OPD_IMM, OPD_CELL, OPD_FIELD, OPD_ELEM, OPD_WCELL, OPD_WFIELD } OpdKind;
typedef struct {
    OpdKind  kind;
    uint64_t v;        /* IMM: value. Others: static address of the scalar, word or list header */
    uint32_t layout;   /* FIELD, WFIELD: index into layouts. ELEM: element width in bits */
    Index    ix;       /* FIELD: field number. ELEM, WCELL, WFIELD: element number */
    Index    ix2;      /* WFIELD: field number */
} Operand;
typedef struct { unsigned nfields; uint8_t shift[48], width[48]; } Layout;   /* shift: bit position of the field's lowest bit */
typedef struct { unsigned nbits; uint64_t mask, lo, hi; } IrCodeSet;
typedef enum { I_MOVE, I_BIN, I_SHL, I_SHR, I_ADDR, I_JUMP, I_BR, I_BR_IN,
               I_ALLOC, I_CALL, I_RET, I_STOP, I_TRAP } IrOp;
typedef struct {
    IrOp op;
    char sub;          /* I_BIN: + - * / & | ^   I_BR: < > = n(≠) l(≤) g(≥)   I_BR_IN: 'n' if negated, else 0 */
    Operand dst, a, b; /* I_MOVE dst←a. I_BIN dst←a sub b. I_SHL/I_SHR dst←a by aux. I_ADDR dst←address of a.
                          I_BR compares a, b. I_BR_IN tests a. I_ALLOC: dst = header cell, a = length */
    uint32_t target;   /* I_JUMP, I_BR, I_BR_IN, I_CALL: instruction index */
    uint32_t aux;      /* I_SHL/I_SHR: count. I_BR_IN: codeset index. I_ALLOC: element width, 0 = one cell per element. I_TRAP: ErrCode */
    SrcLoc loc;        /* the whole location of the statement, expansion index included */
} Instr;
typedef struct { const char *name; uint64_t addr; } IrSym;
typedef struct {
    const char *profile_id; unsigned word_bits, arith_bits;
    Instr *instrs; size_t ninstrs;
    Layout *layouts; size_t nlayouts;
    IrCodeSet *codesets; size_t ncodesets;
    IrSym *syms; size_t nsyms;         /* named storage in address order */
    uint64_t static_cells;             /* cells 1…static_cells are static; the heap starts at static_cells+1 */
    Expansion *exps; size_t nexps;     /* copied so runtime failures can print expansion notes */
} IrProgram;

/* Lowers a checked program. A check-only profile fails with P_NO_BACKEND
   through diag_fail; the checked input is otherwise assumed valid. */
IrProgram *lower(Arena *, Diag *, const Profile *, const Program *, const Sema *);

/* One line per instruction, in the format of the plan's Task 6. */
void ir_print(const IrProgram *, FILE *);

#endif
