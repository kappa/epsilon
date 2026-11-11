#ifndef EPSILON_BACKEND_H
#define EPSILON_BACKEND_H

#include <stddef.h>
#include <stdio.h>

#include "diag.h"
#include "ir.h"
#include "vm.h"

/* The seam between the translator and whatever executes an IrProgram. A
   backend sees the IR and these options only, never the AST or Sema. */

typedef struct {
    VmOpts vm;
    const char **dump; size_t ndump;   /* storage names printed as NAME=decimal after стоп, in this order */
} RunOpts;

typedef struct {
    const char *name;
    /* Returns the process exit code: 0 after стоп, 2 on a runtime failure
       (printed with diag_print to stderr), 64 for an unknown dump name. */
    int (*run)(const IrProgram *, const RunOpts *, FILE *out, Diag *);
} Backend;

const Backend *backend_find(const char *name);   /* registry: { "vm" }; NULL if unknown */

#endif
