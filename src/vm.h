#ifndef EPSILON_VM_H
#define EPSILON_VM_H

#include <stdbool.h>
#include <stdint.h>

#include "diag.h"
#include "ir.h"

/* The portable-45 virtual machine: executes an IrProgram under the profile's
   decisions table (Global Constraints). Every undefined case is a coded
   runtime failure; nothing is truncated, wrapped or zero-filled. */

typedef struct { uint64_t memory_words, max_steps; unsigned max_call_depth; } VmOpts;
#define VM_DEFAULTS ((VmOpts){ 1u << 20, 0, 1024 })           /* max_steps 0 = unlimited */

typedef struct Vm Vm;

Vm     *vm_new(const IrProgram *, VmOpts);                    /* aborts the process on host OOM; growing
                                                                  memory in vm_run reports R_OUT_OF_MEMORY */
ErrCode vm_run(Vm *, Diag *);            /* E_OK when I_STOP executes; otherwise diag_set(code, instr loc, …) and return the code */
bool    vm_peek(const Vm *, uint64_t addr, uint64_t *value);  /* false if out of range or undefined */
void    vm_free(Vm *);

#endif
