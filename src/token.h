#ifndef EPSILON_TOKEN_H
#define EPSILON_TOKEN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "util.h"
#include "diag.h"

typedef enum { T_EOF, T_NAME, T_PNAME, T_NUMBER, T_RADIX, T_QUOTED, T_STRING,
  T_BEGIN, T_END, T_STOP, T_GOTO, T_YES, T_WORD, T_VECTOR, T_WORDS_OF, T_CONST, T_CODE, T_PROC, T_CLOSED, T_OPEN,
  T_COMMA, T_COLON, T_SEMI, T_ASSIGN, T_EQ, T_QUESTION, T_LPAREN, T_RPAREN, T_LBRACK, T_RBRACK, T_STAR,
  T_PLUS, T_MINUS, T_TIMES, T_SLASH, T_AND, T_OR, T_XOR, T_SHL, T_SHR, T_UP,
  T_LT, T_LE, T_GT, T_GE, T_NE, T_IN, T_NOTIN } TokKind;

typedef struct { TokKind kind; const char *text; uint32_t len; SrcLoc loc; } Token;   /* text: NUL-terminated arena copy */
typedef struct { Token *data; size_t len, cap; } TokenVec;                            /* always ends with T_EOF */

const char *tok_name(TokKind);                 /* enum spelling without "T_": "BEGIN", "NAME" */

/* Fails through diag_fail; strict rejects the ASCII operator aliases from the
   first `начало` on. */
TokenVec lex(Arena *, Diag *, const char *src, size_t n, bool strict, uint32_t file);

/* Names and numbers written with spaces inside (docs/source-text.md):
   a name absorbs the names and numbers directly after it, and adjacent numbers
   are one number. t: n tokens of one file's program text. Records each
   joined name's location in Diag.joins; warns W_JOINED_NUMBER. */
bool     radix_value(const Token *t, uint64_t max, uint64_t *v);   /* a T_RADIX token's value; false if above max */
TokenVec join_spaced(Arena *, Diag *, const Token *t, size_t n, bool strict);

#endif
