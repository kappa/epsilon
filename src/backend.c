#include "backend.h"

#include <inttypes.h>
#include <string.h>

static const IrSym *find_sym(const IrProgram *p, const char *name) {
    for (size_t i = 0; i < p->nsyms; i++)
        if (strcmp(p->syms[i].name, name) == 0) return &p->syms[i];
    return NULL;
}

static int vm_backend_run(const IrProgram *p, const RunOpts *o, FILE *out, Diag *d) {
    for (size_t i = 0; i < o->ndump; i++)
        if (!find_sym(p, o->dump[i])) {
            fprintf(stderr, "epsilon: --dump: the program has no storage named '%s'\n", o->dump[i]);
            return 64;
        }

    Vm *vm = vm_new(p, o->vm);
    int status = 0;
    if (vm_run(vm, d) != E_OK) {
        diag_print(d, stderr);
        status = 2;
    } else {
        for (size_t i = 0; i < o->ndump; i++) {
            uint64_t v;
            if (vm_peek(vm, find_sym(p, o->dump[i])->addr, &v)) fprintf(out, "%s=%" PRIu64 "\n", o->dump[i], v);
            else fprintf(out, "%s=<undefined>\n", o->dump[i]);
        }
    }
    vm_free(vm);
    return status;
}

static const Backend backends[] = {
    { "vm", vm_backend_run },
};

const Backend *backend_find(const char *name) {
    for (size_t i = 0; i < sizeof backends / sizeof backends[0]; i++)
        if (strcmp(backends[i].name, name) == 0) return &backends[i];
    return NULL;
}
