#ifndef EPSILON_EXPAND_H
#define EPSILON_EXPAND_H

#include <stddef.h>

#include "util.h"
#include "diag.h"
#include "profile.h"
#include "token.h"

typedef struct { const char *key; SrcLoc loc; } MacroName;                   /* key: name_key of the name */
typedef struct { TokenVec tokens; MacroName *macros; size_t nmacros; } Expanded;  /* tokens end with T_EOF */

/* LS §7.9: removes open procedure descriptions and splices their bodies in at
   each call, non-hygienically. Every copied body token gets loc.exp pointing
   at a new entry of d->exps (pushed into the arena; index 0 is reserved).
   macros lists the descriptions seen, in order. Fails through diag_fail. */
Expanded expand_open(Arena *, Diag *, const Profile *, TokenVec in);

#endif
