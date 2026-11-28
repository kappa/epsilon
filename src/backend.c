/* isatty and fileno are POSIX, which reserves this name for the application to define, before any header. */
/* NOLINTNEXTLINE(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp) */
#define _POSIX_C_SOURCE 200809L

#include "backend.h"

#include <inttypes.h>
#include <string.h>
#include <unistd.h>

static const IrSym *find_sym(const IrProgram *p, const char *name) {
    for (size_t i = 0; i < p->nsyms; i++)
        if (!p->syms[i].hidden && strcmp(p->syms[i].name, name) == 0) return &p->syms[i];
    return NULL;
}

static int vm_backend_run(const IrProgram *p, const RunOpts *o, FILE *out, Diag *d) {
    for (size_t i = 0; i < o->ndump; i++)
        if (!find_sym(p, o->dump[i])) {
            fprintf(stderr, "epsilon: --dump: the program has no storage named '%s'\n", o->dump[i]);
            return 64;
        }

    VmOpts vo = o->vm;
    vo.out = out;
    vo.in = stdin;
    vo.err = stderr;
    vo.prompts = isatty(fileno(stdin)) == 1;
    Vm *vm = vm_new(p, vo);
    int status = 0;
    if (vm_run(vm, d) != E_OK) {
        fflush(out);
        diag_print(d, stderr);
        status = 2;
    } else {
        for (size_t i = 0; i < o->ndump; i++) {
            uint64_t v;
            if (vm_peek(vm, find_sym(p, o->dump[i])->addr, &v)) fprintf(out, "%s=%" PRIu64 "\n", o->dump[i], v);
            else fprintf(out, "%s=<undefined>\n", o->dump[i]);
        }
    }
    unsigned failed = vm_close(vm);
    if (failed) {
        fflush(out);
        fprintf(stderr, "epsilon: write error on channel %u, a file still open at the end of the run\n", failed);
        status = 2;
    }
    vm_free(vm);
    return status;
}

static const Backend backends[] = {
    { "vm", "ФЭСМ", 4, vm_backend_run },
};

const Backend *backend_find(const Machine *machine, const char *name) {
    for (size_t i = 0; i < sizeof backends / sizeof backends[0]; i++) {
        const Backend *b = &backends[i];
        if (strcmp(b->machine, machine->name) == 0 && b->machine_version == machine->version
            && (!name || strcmp(b->name, name) == 0))
            return b;
    }
    return NULL;
}
