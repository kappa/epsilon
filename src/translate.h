#ifndef EPSILON_TRANSLATE_H
#define EPSILON_TRANSLATE_H

#include <stdbool.h>
#include <stddef.h>

#include "util.h"
#include "diag.h"
#include "profile.h"
#include "token.h"
#include "expand.h"

/* Stages in pipeline order; translate stops after `upto`. */
typedef enum { STAGE_LEX, STAGE_EXPAND } Stage;

typedef struct { TokenVec tokens; Expanded expanded; } Translation;

/* Owns the setjmp; false => d->code is set. All results live in the arena. */
bool translate(Arena *, Diag *, const Profile *, const char *src, size_t n,
               bool strict, Stage upto, Translation *out);

#endif
