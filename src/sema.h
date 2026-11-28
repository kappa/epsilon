#ifndef EPSILON_SEMA_H
#define EPSILON_SEMA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "util.h"
#include "diag.h"
#include "machine.h"
#include "expand.h"
#include "ast.h"

typedef enum { SY_SCALAR, SY_CONST, SY_WORD, SY_VECTOR, SY_WORDVECTOR, SY_LABEL, SY_CLOSED, SY_OPEN } SymKind;

static inline bool symkind_has_storage(SymKind k) { return k == SY_SCALAR || k == SY_WORD || k == SY_VECTOR || k == SY_WORDVECTOR; }
typedef struct {
    const char *key; SymKind kind; SrcLoc loc;
    uint32_t storage;                    /* SCALAR, WORD, VECTOR, WORDVECTOR: 0-based ordinal in creation order */
    uint64_t value;                      /* SY_CONST */
    unsigned nwidths, widths[SYLLABLES_MAX];        /* WORD, WORDVECTOR syllables; VECTOR: widths[0] */
    const Stmt *decl;                    /* SY_CLOSED: its ST_PROC; SY_LABEL: the labelled statement */
    bool as_data, jumped;                /* SY_LABEL: read, assigned or under ↑ somewhere in the program; a jump target somewhere */
    uint32_t data;                       /* SY_LABEL: 1 + its index in Sema.words; 0 if it labels no data word */
} Symbol;
typedef struct { const Stmt *stmt; uint64_t value; bool first; } DataWord;   /* first: begins a data block */
typedef struct { const char *key; CodeSet set; } CodeSym;
typedef struct { Symbol **syms; size_t nsyms; CodeSym *codes; size_t ncodes; uint32_t nstorage;
                 DataWord *words; size_t nwords;          /* docs/fesm.md, "Data words"; in source order */
} Sema;

/* LS §2.3: value names, labels and procedure names share one namespace; code
   names have their own. syms is in creation order: macros, labels, then the
   textual walk (destination before right-hand side, formals at their
   declaration). Fails through diag_fail; W_CONFUSABLE goes to diag_warn. strict
   rejects names beginning with 'ь' or 'Ь' (LS §3.5). rank[f]: the position of file f
   in load order, so a clash between files is reported in the later one; NULL with
   nrank 0 for a single file. */
Sema *sema_check(Arena *, Diag *, const Machine *, const Program *, const MacroName *, size_t nmacros,
                 const uint32_t *rank, size_t nrank, bool strict);
const Symbol  *sema_lookup(const Sema *, const char *key);   /* NULL if absent */
const CodeSym *sema_code(const Sema *, const char *key);     /* NULL if absent */

#endif
