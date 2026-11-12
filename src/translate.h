#ifndef EPSILON_TRANSLATE_H
#define EPSILON_TRANSLATE_H

#include <stdbool.h>
#include <stddef.h>

#include "util.h"
#include "diag.h"
#include "feature.h"
#include "token.h"
#include "header.h"
#include "expand.h"
#include "ast.h"
#include "sema.h"
#include "ir.h"

enum { TRANSLATE_SOURCE_MAX = 16u * 1024 * 1024 };   /* bytes; larger is E_SOURCE_TOO_BIG */

/* Stages in pipeline order; translate stops after `upto`. */
typedef enum { STAGE_LEX, STAGE_HEADER, STAGE_EXPAND, STAGE_PARSE, STAGE_SEMA, STAGE_LOWER } Stage;

/* tokens: the whole file. Stages after STAGE_HEADER see config.machine and
   the tokens from header.body on. */
typedef struct { TokenVec tokens; Header header; Config config; Expanded expanded;
                 Program *ast; Sema *sema; IrProgram *ir; } Translation;

/* Owns the setjmp; false => d->code is set. All results live in the arena. */
bool translate(Arena *, Diag *, const Selection *, const char *src, size_t n,
               bool strict, Stage upto, Translation *out);

#endif
