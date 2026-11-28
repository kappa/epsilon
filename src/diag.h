#ifndef EPSILON_DIAG_H
#define EPSILON_DIAG_H

#include <setjmp.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "util.h"

typedef struct { uint32_t line, col, exp, file; } SrcLoc;    /* exp: 0 = written by the user, else index into Diag.exps;
                                                               file: index into Diag.files, 0 = the file named on the command line */
typedef struct { SrcLoc call; const char *macro; bool construct; } Expansion;   /* call.exp links to the enclosing expansion;
                                                                                  construct: of the translator, not an open procedure */

/* In a name key, NAME_MARK and a file index in decimal follow the significant characters
   of a private name from a needed file (docs/program-header.md, "Private names"). The byte
   is never valid UTF-8, so no source text contains it; diag removes both from messages. */
enum { NAME_MARK = 0xFF };

/* The prefix of each code selects its class word: E_ error, M_ machine error,
   R_ runtime failure, W_ warning. */
#define ERR_CODES(X) \
    X(E_OK) \
    X(E_SOURCE_TOO_BIG) X(E_BAD_UTF8) X(E_BAD_CHAR) X(E_UNTERMINATED_QUOTE) X(E_UNTERMINATED_COMMENT) X(E_COMMENT_IN_STRICT) X(E_ALIAS_IN_STRICT) \
    X(E_OPEN_SYNTAX) X(E_OPEN_ARITY) X(E_OPEN_DEPTH) X(E_OPEN_SIZE) X(E_OPEN_FORMAL_IN_INNER) \
    X(E_SYNTAX) X(E_TRAILING) X(E_NUM_RANGE) X(E_BAD_DIGIT) X(E_BAD_BITS) X(E_CODE_RANGE) X(E_WIDTH) \
    X(E_DUP_NAME) X(E_UNDEF_LABEL) X(E_UNDECLARED) X(E_USE_BEFORE_DECL) X(E_KIND) X(E_BAD_NAME) \
    X(E_RESERVED_NAME) X(E_ARITY) X(E_SYLLABLE_INDEX) X(E_SHIFT_COUNT) X(E_NESTING) X(E_STATEMENTS) \
    X(E_HEADER_SYNTAX) X(E_HEADER_UNKNOWN) X(E_HEADER_DUP) X(E_HEADER_ORDER) X(E_HEADER_IN_STRICT) \
    X(E_FEATURE_UNKNOWN) X(E_FEATURE_DEPENDENCY) X(E_FEATURE_CONFLICT) X(E_LIBRARY) \
    X(M_COMMAND) X(M_LABEL_AS_DATA) X(M_NO_BACKEND) \
    X(R_ARITH_RANGE) X(R_NEGATIVE) X(R_DIV_ZERO) X(R_WIDTH_OVERFLOW) X(R_UNINIT) X(R_BAD_ADDRESS) \
    X(R_INDEX_ZERO) X(R_SYLLABLE_INDEX) X(R_OUT_OF_MEMORY) X(R_CALL_DEPTH) X(R_RETURN_WITHOUT_CALL) \
    X(R_FELL_OFF_END) X(R_STEP_LIMIT) X(R_BAD_CHARACTER) X(R_BAD_BYTE) X(R_DATA_EXECUTED) X(R_SHIFT_COUNT) \
    X(W_CONFUSABLE) X(W_JOINED_NAME) X(W_JOINED_NUMBER) X(W_MIXED_KEYWORDS) X(W_OCTAL) X(W_CONSTANT_ADDRESS) X(W_VALUE_AS_ADDRESS)

#define ERR_ENUM_ITEM(name) name,
typedef enum { ERR_CODES(ERR_ENUM_ITEM) } ErrCode;
#undef ERR_ENUM_ITEM

typedef struct {
    jmp_buf jb; FILE *warn_out;                              /* warn_out NULL = count only */
    ErrCode code; SrcLoc loc; char msg[512];
    struct { Expansion *data; size_t len, cap; } exps;       /* index 0 is unused */
    struct { const char **data; size_t len, cap; } files;    /* files.data[0] is the main file's name */
    struct { SrcLoc *data; size_t len, cap; } joins;         /* where each name written with spaces starts */
    int warnings; ErrCode warn_code; SrcLoc warn_loc;        /* the last warning */
} Diag;

uint32_t diag_add_file(Diag *, Arena *, const char *path); /* returns its index; path is not copied */
/* path as written into a message: each byte that is not part of valid UTF-8 becomes \xHH, so
   a NAME_MARK in a message can only come from a name key. */
const char *diag_path(Arena *, const char *path);
const char *diag_file_name(const Diag *, uint32_t file);        /* Diag.files[file], or "?" */
const char *err_name(ErrCode);                               /* "E_DUP_NAME" */
_Noreturn void diag_fail(Diag *, ErrCode, SrcLoc, const char *fmt, ...);  /* records, then longjmp(jb, 1) */
void diag_set (Diag *, ErrCode, SrcLoc, const char *fmt, ...);            /* records without jumping (VM) */
void diag_warn(Diag *, ErrCode, SrcLoc, const char *fmt, ...);
bool diag_joined(const Diag *, SrcLoc);                      /* a name written with spaces starts there; exp is ignored */
void diag_print(const Diag *, FILE *);                       /* the recorded failure, as docs/translator.md describes */

#endif
