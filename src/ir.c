#include "ir.h"

#include <inttypes.h>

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

void ir_print(const IrProgram *p, const Diag *d, FILE *out) {
    uint32_t file = UINT32_MAX, line = 0, exp = 0;
    for (size_t i = 0; i < p->ninstrs; i++) {
        const Instr *in = &p->instrs[i];
        if (d && (in->loc.file != file || in->loc.line != line || in->loc.exp != exp)) {
            file = in->loc.file; line = in->loc.line; exp = in->loc.exp;
            fprintf(out, "; %s:%" PRIu32, diag_file_name(d, file), line);
            size_t steps = 0;                                   /* each call that brought the text here, innermost first */
            for (uint32_t e = exp; e != 0 && e < d->exps.len && steps++ < d->exps.len; e = d->exps.data[e].call.exp)
                fprintf(out, " from %s:%" PRIu32, diag_file_name(d, d->exps.data[e].call.file), d->exps.data[e].call.line);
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
        fputc('\n', out);
    }
}
