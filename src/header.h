#ifndef EPSILON_HEADER_H
#define EPSILON_HEADER_H

#include <stdbool.h>
#include <stddef.h>

#include "util.h"
#include "diag.h"
#include "token.h"

typedef struct { const char *name; unsigned version; bool has_version; SrcLoc loc; } Id;
typedef struct { bool is_string; Id id; const char *text; SrcLoc loc; } HeaderItem;
typedef enum { HE_LANGUAGE, HE_MACHINE, HE_DESCRIPTION, HE_NEED, HE_LIBRARY } HeaderWord;
typedef struct { HeaderWord word; SrcLoc loc; HeaderItem *items; size_t nitems; } HeaderEntry;
typedef struct { HeaderEntry *entries; size_t nentries; size_t body; } Header;

/* all: the lexed file, ending with T_EOF. body is the index of the first
   T_BEGIN, or 0 with no entries if the file has none. Fails through diag_fail. */
Header header_parse(Arena *, Diag *, TokenVec all, bool strict);
/* "ФЭСМ-2" → name "ФЭСМ", version 2. false if text is not an id. loc is left zero. */
bool   id_parse(Arena *, const char *text, Id *out);

#endif
