#include "vm.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

struct Vm {
    const IrProgram *p;
    VmOpts o;
    uint64_t *mem;         /* cells 0…ncells-1; cell 0 is never valid */
    uint8_t *def;          /* one "defined" bit per cell */
    uint64_t ncells;
    uint32_t *stack;       /* return addresses */
    unsigned depth;
    uint64_t word_mask, arith_max;
    Diag *d;
    const Instr *in;       /* the executing instruction, for failure locations */
};

static uint64_t low_bits(unsigned n) { return n >= 64 ? UINT64_MAX : ((uint64_t)1 << n) - 1; }

static void *xcalloc(size_t n, size_t size) {
    void *p = calloc(n ? n : 1, size);
    if (!p) { fputs("epsilon: out of host memory\n", stderr); abort(); }
    return p;
}

Vm *vm_new(const IrProgram *p, VmOpts o) {
    Vm *vm = xcalloc(1, sizeof *vm);
    vm->p = p;
    vm->o = o;
    vm->ncells = p->static_cells + 1;
    vm->mem = xcalloc((size_t)vm->ncells, sizeof *vm->mem);
    vm->def = xcalloc((size_t)(vm->ncells + 7) / 8, 1);
    vm->stack = xcalloc(o.max_call_depth, sizeof *vm->stack);
    vm->word_mask = low_bits(p->word_bits);
    vm->arith_max = low_bits(p->arith_bits);
    return vm;
}

void vm_free(Vm *vm) {
    if (!vm) return;
    free(vm->mem);
    free(vm->def);
    free(vm->stack);
    free(vm);
}

static bool defined(const Vm *vm, uint64_t a) { return vm->def[a / 8] >> (a % 8) & 1; }

bool vm_peek(const Vm *vm, uint64_t addr, uint64_t *value) {
    if (addr == 0 || addr >= vm->ncells || !defined(vm, addr)) return false;
    *value = vm->mem[addr];
    return true;
}

/* Records a runtime failure at the executing instruction and returns its code. */
static ErrCode fail(Vm *vm, ErrCode code, const char *fmt, ...) {
    char msg[sizeof vm->d->msg];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    diag_set(vm->d, code, vm->in->loc, "%s", msg);
    return code;
}

/* Operand kinds and instructions that Task 8 (packed fields, lists,
   addresses, allocation) adds. Lowered programs using them stop here. */
_Noreturn static void not_implemented(const Vm *vm, const char *what) {
    fprintf(stderr, "epsilon: vm: %s is not implemented yet (instruction %zu)\n",
            what, (size_t)(vm->in - vm->p->instrs));
    abort();
}

/* An IrProgram that lowering cannot produce. */
_Noreturn static void bad_ir(const Vm *vm, const char *what) {
    fprintf(stderr, "epsilon: vm: malformed IR: %s (instruction %zu)\n",
            what, (size_t)(vm->in - vm->p->instrs));
    abort();
}

/* "'x' (cell 3)" for named storage, "cell 5" for call temporaries. */
static const char *cell_name(const Vm *vm, uint64_t a, char *buf, size_t n) {
    const IrProgram *p = vm->p;
    if (a >= 1 && a <= p->nsyms && p->syms[a - 1].addr == a)
        snprintf(buf, n, "'%s' (cell %" PRIu64 ")", p->syms[a - 1].name, a);
    else
        snprintf(buf, n, "cell %" PRIu64, a);
    return buf;
}

static ErrCode read_cell(Vm *vm, uint64_t a, uint64_t *out) {
    char name[256];
    if (a == 0 || a >= vm->ncells)
        return fail(vm, R_BAD_ADDRESS, "address %" PRIu64 " is outside memory 1…%" PRIu64, a, vm->ncells - 1);
    if (!defined(vm, a))
        return fail(vm, R_UNINIT, "%s is read before it is assigned", cell_name(vm, a, name, sizeof name));
    *out = vm->mem[a];
    return E_OK;
}

static ErrCode write_cell(Vm *vm, uint64_t a, uint64_t v) {
    if (a == 0 || a >= vm->ncells)
        return fail(vm, R_BAD_ADDRESS, "address %" PRIu64 " is outside memory 1…%" PRIu64, a, vm->ncells - 1);
    vm->mem[a] = v;
    vm->def[a / 8] |= (uint8_t)(1u << (a % 8));
    return E_OK;
}

static ErrCode read_opd(Vm *vm, const Operand *o, uint64_t *out) {
    switch (o->kind) {
    case OPD_IMM:  *out = o->v; return E_OK;
    case OPD_CELL: return read_cell(vm, o->v, out);
    case OPD_FIELD: case OPD_ELEM: case OPD_WCELL: case OPD_WFIELD:
        not_implemented(vm, "reading a field, element or word-list operand");
    case OPD_NONE: break;
    }
    bad_ir(vm, "operand without a kind");
}

static ErrCode write_opd(Vm *vm, const Operand *o, uint64_t v) {
    switch (o->kind) {
    case OPD_CELL: return write_cell(vm, o->v, v);
    case OPD_FIELD: case OPD_ELEM: case OPD_WCELL: case OPD_WFIELD:
        not_implemented(vm, "writing a field, element or word-list operand");
    case OPD_NONE: case OPD_IMM: break;
    }
    bad_ir(vm, "destination is not storage");
}

static const char *arith_sign(char op) {
    switch (op) {
    case '+': return "+";
    case '-': return "−";
    case '*': return "×";
    default:  return "/";
    }
}

/* portable-45: both operands and the result of + − × / lie in 0…2^arith_bits−1. */
static ErrCode arith(Vm *vm, char op, uint64_t a, uint64_t b, uint64_t *r) {
    uint64_t max = vm->arith_max;
    const char *s = arith_sign(op);
    if (a > max || b > max)
        return fail(vm, R_ARITH_RANGE, "operand %" PRIu64 " of %" PRIu64 " %s %" PRIu64
                    " exceeds the arithmetic range 0…%" PRIu64, a > max ? a : b, a, s, b, max);
    switch (op) {
    case '+':
        if (a > max - b)
            return fail(vm, R_ARITH_RANGE, "%" PRIu64 " + %" PRIu64 " exceeds the arithmetic range 0…%" PRIu64, a, b, max);
        *r = a + b;
        return E_OK;
    case '-':
        if (a < b) return fail(vm, R_NEGATIVE, "%" PRIu64 " − %" PRIu64 " is negative", a, b);
        *r = a - b;
        return E_OK;
    case '*':
        if (a != 0 && b > max / a)
            return fail(vm, R_ARITH_RANGE, "%" PRIu64 " × %" PRIu64 " exceeds the arithmetic range 0…%" PRIu64, a, b, max);
        *r = a * b;
        return E_OK;
    default:
        if (b == 0) return fail(vm, R_DIV_ZERO, "%" PRIu64 " / 0: division by zero", a);
        *r = a / b;
        return E_OK;
    }
}

static ErrCode binary(Vm *vm, char op, uint64_t a, uint64_t b, uint64_t *r) {
    switch (op) {
    case '&': *r = a & b; return E_OK;
    case '|': *r = a | b; return E_OK;
    case '^': *r = a ^ b; return E_OK;
    default:  return arith(vm, op, a, b, r);
    }
}

static bool compare(char rel, uint64_t a, uint64_t b) {
    switch (rel) {
    case '<': return a < b;
    case '>': return a > b;
    case '=': return a == b;
    case 'n': return a != b;
    case 'l': return a <= b;
    default:  return a >= b;      /* 'g' */
    }
}

/* portable-45 ∈: the value has no bits above the pattern and its masked bits lie in lo…hi. */
static bool member(const IrCodeSet *c, uint64_t v) {
    uint64_t m = v & c->mask;
    return v <= low_bits(c->nbits) && c->lo <= m && m <= c->hi;
}

/* Executes the instruction at *pc, leaving the next one in *pc. E_OK continues;
   STOP_REACHED ends the run successfully; any other code is a recorded failure. */
enum { STOP_REACHED = -1 };

static int step(Vm *vm, uint32_t *pc) {
    const Instr *in = vm->in = &vm->p->instrs[*pc];
    uint64_t a = 0, b = 0, r = 0;
    ErrCode e;
    *pc += 1;
    switch (in->op) {
    case I_MOVE:
        if ((e = read_opd(vm, &in->a, &a))) return e;
        return write_opd(vm, &in->dst, a);
    case I_BIN:
        if ((e = read_opd(vm, &in->a, &a)) || (e = read_opd(vm, &in->b, &b))) return e;
        if ((e = binary(vm, in->sub, a, b, &r))) return e;
        return write_opd(vm, &in->dst, r);
    case I_SHL:
        if ((e = read_opd(vm, &in->a, &a))) return e;
        return write_opd(vm, &in->dst, in->aux >= vm->p->word_bits ? 0 : (a << in->aux) & vm->word_mask);
    case I_SHR:
        if ((e = read_opd(vm, &in->a, &a))) return e;
        return write_opd(vm, &in->dst, in->aux >= 64 ? 0 : a >> in->aux);
    case I_JUMP:
        *pc = in->target;
        return E_OK;
    case I_BR:
        if ((e = read_opd(vm, &in->a, &a)) || (e = read_opd(vm, &in->b, &b))) return e;
        if (compare(in->sub, a, b)) *pc = in->target;
        return E_OK;
    case I_BR_IN:
        if ((e = read_opd(vm, &in->a, &a))) return e;
        if (in->aux >= vm->p->ncodesets) bad_ir(vm, "code set index out of range");
        if (member(&vm->p->codesets[in->aux], a) != (in->sub == 'n')) *pc = in->target;
        return E_OK;
    case I_CALL:
        if (vm->depth >= vm->o.max_call_depth)
            return fail(vm, R_CALL_DEPTH, "closed call nesting exceeds the limit of %u", vm->o.max_call_depth);
        vm->stack[vm->depth++] = *pc;
        *pc = in->target;
        return E_OK;
    case I_RET:
        if (vm->depth == 0)
            return fail(vm, R_RETURN_WITHOUT_CALL, "end of a closed procedure reached without a call to return to");
        *pc = vm->stack[--vm->depth];
        return E_OK;
    case I_STOP:
        return STOP_REACHED;
    case I_TRAP:
        if (in->aux == R_FELL_OFF_END)
            return fail(vm, R_FELL_OFF_END, "execution reached the end of the program without 'стоп'");
        return fail(vm, (ErrCode)in->aux, "trap %s", err_name((ErrCode)in->aux));
    case I_ADDR:
        not_implemented(vm, "address-of (↑)");
    case I_ALLOC:
        not_implemented(vm, "list allocation");
    }
    bad_ir(vm, "unknown opcode");
}

ErrCode vm_run(Vm *vm, Diag *d) {
    const IrProgram *p = vm->p;
    uint64_t steps = 0;
    uint32_t pc = 0;
    vm->d = d;
    vm->depth = 0;
    vm->in = p->instrs;
    if (p->ninstrs == 0) bad_ir(vm, "no instructions");
    if (p->static_cells > vm->o.memory_words)
        return fail(vm, R_OUT_OF_MEMORY, "the program needs %" PRIu64 " static cells; the memory limit is %" PRIu64
                    " words", p->static_cells, vm->o.memory_words);
    for (;;) {
        if (pc >= p->ninstrs) bad_ir(vm, "control left the instruction array");
        if (vm->o.max_steps && steps == vm->o.max_steps) {
            vm->in = &p->instrs[pc];
            return fail(vm, R_STEP_LIMIT, "the step limit of %" PRIu64 " instructions is exhausted", steps);
        }
        steps++;
        int r = step(vm, &pc);
        if (r == STOP_REACHED) return E_OK;
        if (r != E_OK) return (ErrCode)r;
    }
}
