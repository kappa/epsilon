#ifndef EPSILON_IR_H
#define EPSILON_IR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "util.h"
#include "diag.h"

/* The backend-neutral program. Nothing in an IrProgram points into the AST,
   Sema or Diag, and this header includes no AST or Sema header: backends see
   the IR alone.
   Everything it holds lives in the arena passed to lower (lower.h). */

typedef struct { bool is_cell; uint64_t v; } IxAtom;              /* literal, or static address whose cell is read */
typedef struct { IxAtom a, b; char op; } Index;                   /* op: 0 (a only), '+', '-' */
typedef enum { OPD_NONE, OPD_IMM, OPD_CELL, OPD_SYLLABLE, OPD_ELEM, OPD_WCELL, OPD_WSYLLABLE } OpdKind;
typedef struct {
    OpdKind  kind;
    uint64_t v;        /* IMM: value. Others: static address of the scalar, word or vector head */
    uint32_t layout;   /* SYLLABLE, WSYLLABLE: index into layouts. ELEM: element width in bits */
    Index    ix;       /* SYLLABLE: syllable number. ELEM, WCELL, WSYLLABLE: element number */
    Index    ix2;      /* WSYLLABLE: syllable number */
} Operand;
typedef struct { unsigned nsyllables; uint8_t shift[SYLLABLES_MAX], width[SYLLABLES_MAX]; } Layout;   /* shift: bit position of the syllable's lowest bit */
typedef struct { unsigned nbits; uint64_t mask, lo, hi; } IrCodeSet;
typedef enum { I_MOVE, I_BIN, I_SHL, I_SHR, I_ADDR, I_JUMP, I_BR, I_BR_IN,
               I_ALLOC, I_CALL, I_RET, I_STOP, I_TRAP, I_CMD } IrOp;
typedef struct {
    IrOp op;
    char sub;          /* I_BIN: + - * / & | ^   I_BR: < > = n(≠) l(≤) g(≥)   I_BR_IN: 'n' if negated, else 0 */
    Operand dst, a, b; /* I_MOVE dst←a. I_BIN dst←a sub b. I_SHL/I_SHR dst←a by b. I_ADDR dst←address of a.
                          I_BR compares a, b. I_BR_IN tests a. I_ALLOC: dst = vector head, a = length.
                          I_CMD: a, b inputs (unused: #0), dst output (unused: OPD_NONE); meaning given by the backend */
    uint32_t target;   /* I_JUMP, I_BR, I_BR_IN, I_CALL: instruction index */
    uint32_t aux;      /* I_BR_IN: codeset index. I_ALLOC: element width, 0 = one cell per element. I_TRAP: ErrCode. I_CMD: operation code */
    SrcLoc loc;        /* the whole location of the statement, expansion index included */
} Instr;
typedef struct { const char *name; uint64_t addr; bool hidden; } IrSym;   /* hidden: a private name of a needed file */
typedef struct { uint32_t entry, end; const char *name; } IrProc;   /* closed procedure body: first instruction, index of its I_RET; its name as written */
typedef struct {
    const char *machine_id; unsigned word_bits, arith_bits;
    const char **features; size_t nfeatures;   /* "name-version", in Config order */
    Instr *instrs; size_t ninstrs;
    Layout *layouts; size_t nlayouts;
    IrCodeSet *codesets; size_t ncodesets;
    IrSym *syms; size_t nsyms;         /* named storage in address order */
    IrProc *procs; size_t nprocs;      /* in ascending entry order */
    uint64_t static_cells;             /* cells 1…static_cells are static */
    uint64_t *data; size_t ndata;      /* cells static_cells+1…static_cells+ndata, defined before the first instruction; the heap follows */
    Expansion *exps; size_t nexps;     /* copied so runtime failures can print expansion notes */
} IrProgram;

/* One line per instruction, in the format of docs/ir.md. With a Diag, comment lines say where the
   instructions come from. lines false: "; FILE" where the code of each file begins, the text
   of an open procedure or a construct counting for the file that called it. lines true:
   "; PATH:LINE" before the instructions of each source line, followed by " from PATH:LINE" for each
   open procedure call or construct that put the text there. Either way a call is followed by the
   name of its procedure, and the first mention of a named cell by "@N name". */
void ir_print(const IrProgram *, const Diag *, bool lines, FILE *);

#endif
