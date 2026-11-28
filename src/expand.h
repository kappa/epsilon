#ifndef EPSILON_EXPAND_H
#define EPSILON_EXPAND_H

#include <stddef.h>

#include "util.h"
#include "diag.h"
#include "machine.h"
#include "token.h"

typedef struct { const char *key; SrcLoc loc; } MacroName;                   /* key: name_key of the name */
typedef struct { TokenVec tokens; MacroName *macros; size_t nmacros; } Expanded;  /* tokens end with T_EOF */

/* LS §7.9: removes open procedure declarations and splices their bodies in at
   each call, non-hygienically. Every copied body token gets loc.exp pointing
   at a new entry of d->exps (pushed into the arena; index 0 is reserved).
   macros holds the declarations seen, in order. Fails through diag_fail. */
/* The most tokens a program may have after open procedures and constructs are written out: E_OPEN_SIZE. */
enum { EXPANDED_TOKENS_MAX = 4000000 };

Expanded expand_open(Arena *, Diag *, const Machine *, TokenVec in);

#endif
