#include "ir.h"

#include <inttypes.h>
#include <string.h>
#include <stdlib.h>

static void print_atom(const IxAtom *x, FILE *out) {
    fprintf(out, "%s%" PRIu64, x->is_cell ? "@" : "", x->v);
}

static void print_index(const Index *ix, FILE *out) {
    print_atom(&ix->a, out);
    if (!ix->op) return;
    fputc(ix->op, out);
    print_atom(&ix->b, out);
}

static void print_operand(const Operand *o, FILE *out) {
    if (o->kind == OPD_IMM) { fprintf(out, "#%" PRIu64, o->v); return; }
    fprintf(out, "@%" PRIu64, o->v);
    switch (o->kind) {
    case OPD_SYLLABLE:
        fputs(".s[", out); print_index(&o->ix, out); fputc(']', out);
        break;
    case OPD_ELEM:
        fputc('[', out); print_index(&o->ix, out); fprintf(out, "]:%" PRIu32, o->layout);
        break;
    case OPD_WCELL:
        fputc('[', out); print_index(&o->ix, out); fputc(']', out);
        break;
    case OPD_WSYLLABLE:
        fputc('[', out); print_index(&o->ix, out); fputs("].s[", out); print_index(&o->ix2, out); fputc(']', out);
        break;
    default:
        break;
    }
}

static void print_assign(const char *op, const Instr *in, FILE *out) {
    fprintf(out, "%s ", op);
    print_operand(&in->dst, out);
    fputs(" <- ", out);
    print_operand(&in->a, out);
}

static void print_target(const Instr *in, FILE *out) { fprintf(out, " ->%04" PRIu32, in->target); }

/* A needed file is shown by its file name alone, the program by the path it was given as. */
static const char *shown_file(const Diag *d, uint32_t file) {
    const char *path = diag_file_name(d, file), *slash = strrchr(path, '/');
    return file != 0 && slash ? slash + 1 : path;
}

/* The named storage at address a, or NULL: syms are in address order. */
static const IrSym *sym_at(const IrProgram *p, uint64_t a) {
    size_t lo = 0, hi = p->nsyms;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (p->syms[mid].addr < a) lo = mid + 1; else hi = mid;
    }
    return lo < p->nsyms && p->syms[lo].addr == a ? &p->syms[lo] : NULL;
}

/* Names what the line just printed mentions for the first time: "  ; @5 сумма, @6 знак". */
typedef struct { const IrProgram *p; bool *seen; FILE *out; unsigned n; } Namer;

static void name_cell(Namer *nm, uint64_t a) {
    const IrSym *y = nm->seen ? sym_at(nm->p, a) : NULL;
    if (!y || nm->seen[y - nm->p->syms]) return;
    nm->seen[y - nm->p->syms] = true;
    fprintf(nm->out, "%s@%" PRIu64 " %s", nm->n++ ? ", " : "  ; ", a, y->name);
}

static void name_index(Namer *nm, const Index *ix) {
    if (ix->a.is_cell) name_cell(nm, ix->a.v);
    if (ix->op && ix->b.is_cell) name_cell(nm, ix->b.v);
}

static void name_operand(Namer *nm, const Operand *o) {
    if (o->kind == OPD_NONE || o->kind == OPD_IMM) return;
    name_cell(nm, o->v);
    if (o->kind != OPD_CELL) name_index(nm, &o->ix);
    if (o->kind == OPD_WSYLLABLE) name_index(nm, &o->ix2);
}

static void name_all(Namer *nm, const Instr *in) {
    nm->n = 0;
    if (in->op == I_CALL)
        for (size_t k = 0; k < nm->p->nprocs; k++)
            if (nm->p->procs[k].entry == in->target) fprintf(nm->out, "  ; %s", nm->p->procs[k].name), nm->n++;
    name_operand(nm, &in->dst);
    name_operand(nm, &in->a);
    name_operand(nm, &in->b);
}

/* The file whose text the instruction stands in: where the outermost call was written. */
static uint32_t placed_in(const Diag *d, SrcLoc loc) {
    size_t steps = 0;
    for (uint32_t e = loc.exp; e != 0 && e < d->exps.len && steps++ < d->exps.len; e = loc.exp) loc = d->exps.data[e].call;
    return loc.file;
}

void ir_print(const IrProgram *p, const Diag *d, bool lines, FILE *out) {
    uint32_t file = UINT32_MAX, line = 0, exp = 0, placed = UINT32_MAX;
    Namer nm = { p, d && p->nsyms ? calloc(p->nsyms, sizeof(bool)) : NULL, out, 0 };   /* without the memory: no names */
    for (size_t i = 0; i < p->ninstrs; i++) {
        const Instr *in = &p->instrs[i];
        if (d && !lines && placed_in(d, in->loc) != placed) {
            placed = placed_in(d, in->loc);
            fprintf(out, "; %s\n", shown_file(d, placed));
        }
        if (d && lines && (in->loc.file != file || in->loc.line != line || in->loc.exp != exp)) {
            file = in->loc.file; line = in->loc.line; exp = in->loc.exp;
            fprintf(out, "; %s:%" PRIu32, shown_file(d, file), line);
            size_t steps = 0;                                   /* each call that brought the text here, innermost first */
            for (uint32_t e = exp; e != 0 && e < d->exps.len && steps++ < d->exps.len; e = d->exps.data[e].call.exp)
                fprintf(out, " from %s:%" PRIu32, shown_file(d, d->exps.data[e].call.file), d->exps.data[e].call.line);
            fputc('\n', out);
        }
        fprintf(out, "%04zu ", i);
        switch (in->op) {
        case I_MOVE: print_assign("move", in, out); break;
        case I_ADDR: print_assign("addr", in, out); break;
        case I_BIN:
            print_assign("bin", in, out);
            fprintf(out, " %c ", in->sub);
            print_operand(&in->b, out);
            break;
        case I_SHL: case I_SHR:
            print_assign(in->op == I_SHL ? "shl" : "shr", in, out);
            fputc(' ', out);
            print_operand(&in->b, out);
            break;
        case I_ALLOC:
            print_assign("alloc", in, out);
            fprintf(out, " %" PRIu32, in->aux);
            break;
        case I_JUMP: fputs("jump", out); print_target(in, out); break;
        case I_CALL: fputs("call", out); print_target(in, out); break;
        case I_BR:
            fputs("br ", out);
            print_operand(&in->a, out);
            fprintf(out, " %c ", in->sub);
            print_operand(&in->b, out);
            print_target(in, out);
            break;
        case I_BR_IN:
            fputs("br_in ", out);
            print_operand(&in->a, out);
            fprintf(out, " %s%" PRIu32, in->sub == 'n' ? "!" : "", in->aux);
            print_target(in, out);
            break;
        case I_RET:  fputs("ret", out); break;
        case I_STOP: fputs("stop", out); break;
        case I_TRAP: fprintf(out, "trap %s", err_name((ErrCode)in->aux)); break;
        case I_CMD:
            fprintf(out, "cmd %" PRIu32 " ", in->aux);
            print_operand(&in->a, out);
            fputc(' ', out);
            print_operand(&in->b, out);
            fputs(" -> ", out);
            if (in->dst.kind == OPD_NONE) fputc('_', out); else print_operand(&in->dst, out);
            break;
        }
        if (d) name_all(&nm, in);
        fputc('\n', out);
    }
    free(nm.seen);
}
