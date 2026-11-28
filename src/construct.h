#ifndef EPSILON_CONSTRUCT_H
#define EPSILON_CONSTRUCT_H

#include "util.h"
#include "diag.h"
#include "feature.h"
#include "token.h"

/* The translator part of ВводВывод (docs/vvodvyvod.md, "How ВВОД is translated"):
   replaces each `ВВОД (v, n)` in a file that has the feature by a loop written
   in EPSILON over the library's own input of one character. in: the program
   after open procedures are expanded. Fails through diag_fail. */
TokenVec construct_expand(Arena *, Diag *, const Config *, TokenVec in);

#endif
