#ifndef EPSILON_VM_H
#define EPSILON_VM_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "diag.h"
#include "ir.h"

/* The ФЭСМ virtual machine: executes an IrProgram under the decisions table
   of docs/fesm.md. Every undefined case is a coded
   runtime failure; nothing is truncated, wrapped or zero-filled. */

/* out: the printer; NULL accepts and discards every character. in: the reader's input; NULL is an empty input. */
typedef struct { uint64_t memory_words, max_steps; unsigned max_call_depth; FILE *out, *in;
                 bool undecodable_stops;             /* the reader reports input that is not a character; else it gives U+FFFD */
                 FILE *err;                          /* channel 2 */
                 bool prompts; } VmOpts;             /* someone may be answering: out is transmitted before a read of in */
#define VM_DEFAULTS ((VmOpts){ .memory_words = 1u << 20, .max_call_depth = 1024 })     /* max_steps 0 = unlimited */

typedef struct Vm Vm;

Vm     *vm_new(const IrProgram *, VmOpts);                    /* aborts the process on host OOM; growing
                                                                  memory in vm_run reports R_OUT_OF_MEMORY */
ErrCode vm_run(Vm *, Diag *);            /* E_OK when I_STOP executes; otherwise diag_set(code, instr loc, …) and return the code */
bool    vm_peek(const Vm *, uint64_t addr, uint64_t *value);  /* false if out of range or undefined */
unsigned vm_close(Vm *);                 /* closes the files still open; the first channel that could not write what it held, or 0 */
void    vm_free(Vm *);

#endif
