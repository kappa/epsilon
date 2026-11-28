#include "vm.h"

#include <inttypes.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"

typedef struct { uint32_t ret, proc; } Frame;   /* return address; index into p->procs of the called body */

enum { CH_IN, CH_OUT, CH_ERR, CH_FIRST };          /* standard input, output, error; then opened files */
enum { CHANNELS = 64 };

/* in and out are one stream for a file opened both ways; last is then 'r' or 'w', the direction
   of the last transfer, because C wants a positioning call between the two. */
typedef struct {
    FILE *rd, *wr;
    bool open;
    char last;
    uint64_t in_final;     /* the reader: 0 while input lasts, else what every later read gives */
    unsigned in_bad;       /* the reader: bytes of a broken sequence still to be reported */
} Channel;

struct Vm {
    const IrProgram *p;
    VmOpts o;
    uint64_t *mem;         /* cells 0…cap-1; cell 0 is never valid */
    uint64_t *def;         /* per cell: mask of the bits that have been assigned */
    uint64_t cap;          /* cells held by mem and def */
    uint64_t top;          /* cells 1…top are in use: the static cells, the data, then the heap */
    Frame *stack;          /* return stack */
    unsigned depth;
    uint64_t word_mask, arith_max;
    Diag *d;
    const Instr *in;       /* the executing instruction, for failure locations */
    Channel ch[CHANNELS];  /* the standard input, output and error, then opened files */
};

static uint64_t low_bits(unsigned n) { return n >= 64 ? UINT64_MAX : ((uint64_t)1 << n) - 1; }

_Noreturn static void host_oom(void) {
    fputs("epsilon: out of host memory\n", stderr);
    abort();
}

static void *xcalloc(size_t n, size_t size) {
    void *p = calloc(n ? n : 1, size);
    if (!p) host_oom();
    return p;
}

Vm *vm_new(const IrProgram *p, VmOpts o) {
    Vm *vm = xcalloc(1, sizeof *vm);
    vm->p = p;
    vm->o = o;
    vm->stack = xcalloc(o.max_call_depth, sizeof *vm->stack);
    vm->word_mask = low_bits(p->word_bits);
    vm->arith_max = low_bits(p->arith_bits);
    vm->ch[CH_IN] = (Channel){ .rd = o.in, .open = true };
    vm->ch[CH_OUT] = (Channel){ .wr = o.out, .open = true };
    vm->ch[CH_ERR] = (Channel){ .wr = o.err, .open = true };
    return vm;
}

unsigned vm_close(Vm *vm) {
    unsigned failed = 0;
    for (unsigned k = CH_FIRST; k < CHANNELS; k++) {
        Channel *ch = &vm->ch[k];
        FILE *f = ch->rd ? ch->rd : ch->wr;
        if (!ch->open || !f) continue;
        bool bad = ch->wr && ferror(f);
        if ((fclose(f) != 0 || bad) && ch->wr && !failed) failed = k;
        *ch = (Channel){ 0 };
    }
    return failed;
}

void vm_free(Vm *vm) {
    if (!vm) return;
    vm_close(vm);
    free(vm->mem);
    free(vm->def);
    free(vm->stack);
    free(vm);
}

/* A cell counts as defined, for whole-word reads and vm_peek, if any bit of it is. */
static bool defined(const Vm *vm, uint64_t a) { return vm->def[a] != 0; }

bool vm_peek(const Vm *vm, uint64_t addr, uint64_t *value) {
    if (addr == 0 || addr > vm->top || !defined(vm, addr)) return false;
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

/* An IrProgram that lowering cannot produce. */
_Noreturn static void bad_ir(const Vm *vm, const char *what) {
    if (vm->in)
        fprintf(stderr, "epsilon: vm: malformed IR: %s (instruction %zu)\n", what, (size_t)(vm->in - vm->p->instrs));
    else
        fprintf(stderr, "epsilon: vm: malformed IR: %s\n", what);
    abort();
}

/* Gives mem and def room for cells 0…cap-1; false if the host refuses. On
   failure vm->cap is unchanged, so the VM stays consistent. */
static bool grow(Vm *vm, uint64_t cap) {
    if (cap > SIZE_MAX / sizeof *vm->mem) return false;
    uint64_t *mem = realloc(vm->mem, (size_t)cap * sizeof *mem);
    if (!mem) return false;
    vm->mem = mem;
    uint64_t *def = realloc(vm->def, (size_t)cap * sizeof *def);
    if (!def) return false;
    vm->def = def;
    memset(vm->def + vm->cap, 0, (size_t)(cap - vm->cap) * sizeof *def);
    vm->cap = cap;
    return true;
}

/* Puts n more cells in use, undefined. The limit is checked before any host
   memory is taken; capacity grows geometrically up to cells 0…memory_words,
   falling back to the exact need. A host refusal is R_OUT_OF_MEMORY too. */
static ErrCode extend(Vm *vm, uint64_t n, const char *what) {
    uint64_t limit = vm->o.memory_words;
    if (n > limit - vm->top)
        return fail(vm, R_OUT_OF_MEMORY, "%s needs %" PRIu64 " cells with %" PRIu64 " in use; the memory limit is %"
                    PRIu64 " words", what, n, vm->top, limit);
    uint64_t need = vm->top + n + 1;
    if (need > vm->cap) {
        uint64_t cap = vm->cap > limit / 2 ? limit + 1 : vm->cap * 2;
        if (cap < need) cap = need;
        if (!grow(vm, cap) && (cap == need || !grow(vm, need)))
            return fail(vm, R_OUT_OF_MEMORY, "%s needs %" PRIu64 " cells with %" PRIu64
                        " in use; the host cannot provide that much memory", what, n, vm->top);
    }
    for (uint64_t a = vm->top + 1; a < need; a++) vm->def[a] = 0;
    vm->top += n;
    return E_OK;
}

/* "'x' (cell 3)" for named storage, "cell 5" for the data area and the heap. */
static const char *cell_name(const Vm *vm, uint64_t a, char *buf, size_t n) {
    const IrProgram *p = vm->p;
    if (a >= 1 && a <= p->nsyms && p->syms[a - 1].addr == a)
        snprintf(buf, n, "'%s' (cell %" PRIu64 ")", p->syms[a - 1].name, a);
    else
        snprintf(buf, n, "cell %" PRIu64, a);
    return buf;
}

static ErrCode check_address(Vm *vm, uint64_t a) {
    if (a == 0 || a > vm->top)
        return fail(vm, R_BAD_ADDRESS, "address %" PRIu64 " is outside memory 1…%" PRIu64, a, vm->top);
    return E_OK;
}

/* A whole-word read: some bit must be defined; undefined bits read as zero. */
static ErrCode read_cell(Vm *vm, uint64_t a, uint64_t *out) {
    char name[256];
    ErrCode e;
    if ((e = check_address(vm, a))) return e;
    if (!defined(vm, a))
        return fail(vm, R_UNINIT, "%s is read before it is assigned", cell_name(vm, a, name, sizeof name));
    *out = vm->mem[a];
    return E_OK;
}

static ErrCode write_cell(Vm *vm, uint64_t a, uint64_t v) {
    ErrCode e;
    if ((e = check_address(vm, a))) return e;
    vm->mem[a] = v;
    vm->def[a] = vm->word_mask;
    return E_OK;
}

static ErrCode index_atom(Vm *vm, IxAtom x, uint64_t *out) {
    if (!x.is_cell) { *out = x.v; return E_OK; }
    return read_cell(vm, x.v, out);
}

static ErrCode eval_index(Vm *vm, const Index *ix, uint64_t *out) {
    uint64_t a = 0, b = 0;
    ErrCode e;
    if ((e = index_atom(vm, ix->a, &a))) return e;
    if (ix->op == 0) { *out = a; return E_OK; }
    if ((e = index_atom(vm, ix->b, &b))) return e;
    switch (ix->op) {
    case '+': *out = a + b; return E_OK;
    case '-':
        if (a < b) return fail(vm, R_NEGATIVE, "subscript %" PRIu64 " - %" PRIu64 " is negative", a, b);
        *out = a - b;
        return E_OK;
    }
    bad_ir(vm, "unknown subscript operator");
}

/* Where an operand lives: a whole cell (width 0) or width bits of it starting at shift. */
typedef struct { uint64_t cell; unsigned shift, width; } Place;

static const Layout *layout(const Vm *vm, const Operand *o) {
    if (o->layout >= vm->p->nlayouts) bad_ir(vm, "layout index out of range");
    return &vm->p->layouts[o->layout];
}

static ErrCode element_number(Vm *vm, const Index *ix, uint64_t *k) {
    ErrCode e;
    if ((e = eval_index(vm, ix, k))) return e;
    if (*k == 0) return fail(vm, R_INDEX_ZERO, "element number 0; elements are numbered from 1");
    return E_OK;
}

static ErrCode select_syllable(Vm *vm, const Layout *l, const Index *ix, Place *pl) {
    uint64_t f;
    ErrCode e;
    if ((e = eval_index(vm, ix, &f))) return e;
    if (f == 0 || f > l->nsyllables)
        return fail(vm, R_SYLLABLE_INDEX, "syllable number %" PRIu64 " is outside 1…%u", f, l->nsyllables);
    pl->shift = l->shift[f - 1];
    pl->width = l->width[f - 1];
    return E_OK;
}

/* Element and syllable access, in this order: head defined → element number
   non-zero → syllable number in range → cell in 1…heap top. */
static ErrCode locate(Vm *vm, const Operand *o, Place *pl) {
    unsigned wb = vm->p->word_bits;
    uint64_t h = 0, k = 0;
    ErrCode e;
    *pl = (Place){ o->v, 0, 0 };
    switch (o->kind) {
    case OPD_CELL:
        break;
    case OPD_SYLLABLE:
        if ((e = select_syllable(vm, layout(vm, o), &o->ix, pl))) return e;
        break;
    case OPD_ELEM: {
        unsigned w = o->layout;
        if (w == 0 || w > wb) bad_ir(vm, "element width outside 1…word size");
        unsigned per = wb / w;
        if ((e = read_cell(vm, o->v, &h)) || (e = element_number(vm, &o->ix, &k))) return e;
        pl->cell = h + (k - 1) / per;
        pl->shift = wb - (unsigned)((k - 1) % per + 1) * w;
        pl->width = w;
        break;
    }
    case OPD_WCELL: case OPD_WSYLLABLE:
        if ((e = read_cell(vm, o->v, &h)) || (e = element_number(vm, &o->ix, &k))) return e;
        if (o->kind == OPD_WSYLLABLE && (e = select_syllable(vm, layout(vm, o), &o->ix2, pl))) return e;
        pl->cell = h + k - 1;
        break;
    case OPD_NONE: case OPD_IMM:
        bad_ir(vm, "operand is not storage");
    }
    return check_address(vm, pl->cell);
}

/* A read narrower than the word needs all of its bits defined. */
static ErrCode read_opd(Vm *vm, const Operand *o, uint64_t *out) {
    char name[256];
    Place pl;
    ErrCode e;
    if (o->kind == OPD_IMM) { *out = o->v; return E_OK; }
    if (o->kind == OPD_CELL) return read_cell(vm, o->v, out);            /* the common case, without the general path */
    if ((e = locate(vm, o, &pl))) return e;
    if (!pl.width || pl.width >= vm->p->word_bits) return read_cell(vm, pl.cell, out);
    uint64_t mask = low_bits(pl.width);
    if ((vm->def[pl.cell] >> pl.shift & mask) != mask)
        return fail(vm, R_UNINIT, "bits %u…%u of %s are read before they are all assigned", pl.shift,
                    pl.shift + pl.width - 1, cell_name(vm, pl.cell, name, sizeof name));
    *out = vm->mem[pl.cell] >> pl.shift & mask;
    return E_OK;
}

/* Writing part of a cell defines only those bits; undefined bits stay zero in mem. */
static ErrCode write_opd(Vm *vm, const Operand *o, uint64_t v) {
    char name[256];
    Place pl;
    ErrCode e;
    if (o->kind == OPD_IMM) bad_ir(vm, "destination is not storage");
    if (o->kind == OPD_CELL) return write_cell(vm, o->v, v);
    if ((e = locate(vm, o, &pl))) return e;
    if (!pl.width) return write_cell(vm, pl.cell, v);
    uint64_t mask = low_bits(pl.width);
    if (v > mask)
        return fail(vm, R_WIDTH_OVERFLOW, "value %" PRIu64 " does not fit in %u bits of %s", v, pl.width,
                    cell_name(vm, pl.cell, name, sizeof name));
    uint64_t bits = mask << pl.shift;
    vm->mem[pl.cell] = (vm->mem[pl.cell] & vm->def[pl.cell] & ~bits) | v << pl.shift;
    vm->def[pl.cell] |= bits;
    return E_OK;
}

/* ↑: the static address of a scalar or word, otherwise the computed cell; its contents need not be defined. */
static ErrCode address_of(Vm *vm, const Operand *o, uint64_t *out) {
    Place pl;
    ErrCode e;
    if (o->kind == OPD_CELL || o->kind == OPD_SYLLABLE) { *out = o->v; return E_OK; }
    if ((e = locate(vm, o, &pl))) return e;
    *out = pl.cell;
    return E_OK;
}

/* A vector declaration: ⌈len / ⌊word_bits/width⌋⌉ fresh cells (len cells for a vector of words); none ⇒ head := 0. */
static ErrCode allocate(Vm *vm, const Instr *in) {
    uint64_t len = 0, cells;
    ErrCode e;
    if ((e = read_opd(vm, &in->a, &len))) return e;
    if (in->aux) {
        if (in->aux > vm->p->word_bits) bad_ir(vm, "element width above the word size");
        uint64_t per = vm->p->word_bits / in->aux;
        cells = len / per + (len % per != 0);
    } else {
        cells = len;
    }
    if (cells == 0) return write_opd(vm, &in->dst, 0);
    uint64_t first = vm->top + 1;
    if ((e = extend(vm, cells, "the vector declaration"))) return e;
    return write_opd(vm, &in->dst, first);
}

enum { IN_END = 0x110000, IN_BAD_BYTE, IN_FAILED };
enum { REPLACEMENT = 0xFFFD };
enum { BYTE_END = 256, BYTE_FAILED };
enum { MODE_IN = 1, MODE_OUT, MODE_APPEND, MODE_BOTH };
enum { NAME_MAX_BYTES = 4096 };

/* The channel a command's second field names, NULL if it is not open. */
static ErrCode channel_of(Vm *vm, const Instr *in, Channel **ch) {
    uint64_t k = 0;
    ErrCode e;
    if ((e = read_opd(vm, &in->b, &k))) return e;
    *ch = k < CHANNELS && vm->ch[k].open ? &vm->ch[k] : NULL;
    return E_OK;
}

/* The stream to write to: NULL if the channel cannot be written. *sink: it is a standard
   channel with no stream, which takes anything. */
static FILE *for_output(Vm *vm, Channel *ch, bool *sink) {
    *sink = ch && !ch->wr && (ch == &vm->ch[CH_OUT] || ch == &vm->ch[CH_ERR]);
    if (!ch || !ch->wr) return NULL;
    if (ch->rd == ch->wr && ch->last == 'r') fseek(ch->wr, 0, SEEK_CUR);
    ch->last = 'w';
    return ch->wr;
}

static FILE *for_input(const Vm *vm, Channel *ch) {
    if (!ch || !ch->rd) return NULL;
    if (vm->o.prompts && ch == &vm->ch[CH_IN] && vm->ch[CH_OUT].wr) fflush(vm->ch[CH_OUT].wr);   /* so that a prompt is seen */
    if (ch->rd == ch->wr && ch->last == 'w') fseek(ch->rd, 0, SEEK_CUR);
    ch->last = 'r';
    return ch->rd;
}

/* ФЭСМ (1, x, k, r), docs/fesm.md: a character to channel k. The standard channels
   transmit at least at each line break. The error flag, never cleared, is the result. */
static ErrCode print_char(Vm *vm, const Instr *in) {
    uint64_t c = 0;
    char bytes[4];
    int n;
    ErrCode e;
    Channel *ch;
    bool sink;
    if ((e = read_opd(vm, &in->a, &c))) return e;
    if (c > 0x10FFFF || !(n = utf8_encode((uint32_t)c, bytes)))
        return fail(vm, R_BAD_CHARACTER, "%" PRIu64 " is not a Unicode scalar value", c);
    if ((e = channel_of(vm, in, &ch))) return e;
    FILE *f = for_output(vm, ch, &sink);
    if (!f) return write_opd(vm, &in->dst, sink ? 0 : 1);
    fwrite(bytes, 1, (size_t)n, f);
    if (c == 10 && ch < &vm->ch[CH_FIRST]) fflush(f);
    return write_opd(vm, &in->dst, ferror(f) ? 1 : 0);
}

/* The next byte, or -1 with ch->in_final set once the input has ended or failed. */
static int in_byte(Channel *ch) {
    int b = getc(ch->rd);
    if (b == EOF) ch->in_final = ferror(ch->rd) ? IN_FAILED : IN_END;
    return b;
}

/* ФЭСМ (2, 0, k, r), docs/fesm.md: the next character of channel k, decoded from UTF-8,
   or IN_END, or IN_FAILED; once for each byte that is not part of valid UTF-8, U+FFFD or
   IN_BAD_BYTE. */
static ErrCode read_char(Vm *vm, const Instr *in) {
    Channel *ch;
    ErrCode e;
    if ((e = channel_of(vm, in, &ch))) return e;
    if (ch == &vm->ch[CH_IN] && !ch->rd) return write_opd(vm, &in->dst, IN_END);   /* no input stream */
    if (!for_input(vm, ch)) return write_opd(vm, &in->dst, IN_FAILED);
    uint64_t bad = vm->o.undecodable_stops ? IN_BAD_BYTE : REPLACEMENT;
    if (ch->in_bad) { ch->in_bad--; return write_opd(vm, &in->dst, bad); }
    if (ch->in_final) return write_opd(vm, &in->dst, ch->in_final);
    int b = in_byte(ch);
    if (b < 0) return write_opd(vm, &in->dst, ch->in_final);
    if (b < 0x80) return write_opd(vm, &in->dst, (uint64_t)b);
    /* Unicode Table 3-7: the range of the second byte depends on the first. */
    int more = b >= 0xC2 && b <= 0xDF ? 1 : b >= 0xE0 && b <= 0xEF ? 2 : b >= 0xF0 && b <= 0xF4 ? 3 : 0;
    int lo = b == 0xE0 ? 0xA0 : b == 0xF0 ? 0x90 : 0x80, hi = b == 0xED ? 0x9F : b == 0xF4 ? 0x8F : 0xBF;
    uint32_t cp = (uint32_t)b & (more == 1 ? 0x1F : more == 2 ? 0x0F : 0x07);
    for (int k = 0; k < more; k++, lo = 0x80, hi = 0xBF) {
        int c = in_byte(ch);
        if (c < lo || c > hi) {                       /* the bytes taken so far are each reported */
            if (c >= 0) ungetc(c, ch->rd);
            ch->in_bad = (unsigned)k;
            return write_opd(vm, &in->dst, bad);
        }
        cp = cp << 6 | ((uint32_t)c & 0x3F);
    }
    return write_opd(vm, &in->dst, more ? cp : bad);
}

/* ФЭСМ (3, x, k, r), docs/fesm.md: one byte to channel k. It is not transmitted at once. */
static ErrCode print_byte(Vm *vm, const Instr *in) {
    uint64_t b = 0;
    ErrCode e;
    Channel *ch;
    bool sink;
    if ((e = read_opd(vm, &in->a, &b))) return e;
    if (b > 255) return fail(vm, R_BAD_BYTE, "%" PRIu64 " is not a byte: a byte is 0 to 255", b);
    if ((e = channel_of(vm, in, &ch))) return e;
    FILE *f = for_output(vm, ch, &sink);
    if (!f) return write_opd(vm, &in->dst, sink ? 0 : 1);
    putc((int)b, f);
    return write_opd(vm, &in->dst, ferror(f) ? 1 : 0);
}

/* ФЭСМ (4, 0, k, r), docs/fesm.md: the next byte of channel k, or BYTE_END, or BYTE_FAILED. */
static ErrCode read_byte(Vm *vm, const Instr *in) {
    Channel *ch;
    ErrCode e;
    if ((e = channel_of(vm, in, &ch))) return e;
    if (ch == &vm->ch[CH_IN] && !ch->rd) return write_opd(vm, &in->dst, BYTE_END);
    if (!for_input(vm, ch)) return write_opd(vm, &in->dst, BYTE_FAILED);
    if (ch->in_final) return write_opd(vm, &in->dst, ch->in_final == IN_END ? BYTE_END : BYTE_FAILED);
    int b = in_byte(ch);
    if (b < 0) return write_opd(vm, &in->dst, ch->in_final == IN_END ? BYTE_END : BYTE_FAILED);
    return write_opd(vm, &in->dst, (uint64_t)b);
}

/* ФЭСМ (5, p, m, r), docs/fesm.md: opens the file named by the stored text at address p in
   mode m. The result is its channel, or 0 if it was not opened. */
static ErrCode open_channel(Vm *vm, const Instr *in) {
    uint64_t p = 0, mode = 0, n = 0, c = 0;
    char name[NAME_MAX_BYTES + 4 + 1];                  /* the character that goes over the limit is still written, and the end */
    size_t len = 0, k = CH_FIRST;
    ErrCode e;
    if ((e = read_opd(vm, &in->a, &p)) || (e = read_opd(vm, &in->b, &mode)) || (e = read_cell(vm, p, &n))) return e;
    bool ok = n > 0 && n <= NAME_MAX_BYTES;
    for (uint64_t i = 1; ok && i <= n; i++) {
        if ((e = read_cell(vm, p + i, &c))) return e;
        int bytes = c > 0 && c <= 0x10FFFF ? utf8_encode((uint32_t)c, name + len) : 0;
        ok = bytes > 0 && (len += (size_t)bytes) <= NAME_MAX_BYTES;
    }
    name[len] = '\0';
    while (k < CHANNELS && vm->ch[k].open) k++;
    FILE *f = NULL;
    if (ok && k < CHANNELS) {
        if (mode == MODE_IN) f = fopen(name, "rb");
        else if (mode == MODE_OUT) f = fopen(name, "wb");
        /* cppcheck-suppress seekOnAppendedFile -- not for the writes: so that the position told at once is the length, which C leaves open */
        else if (mode == MODE_APPEND && (f = fopen(name, "ab"))) fseek(f, 0, SEEK_END);
        else if (mode == MODE_BOTH) f = fopen(name, "r+b");
    }
    if (!f) return write_opd(vm, &in->dst, 0);
    vm->ch[k] = (Channel){ .rd = mode == MODE_IN || mode == MODE_BOTH ? f : NULL,
                           .wr = mode == MODE_IN ? NULL : f, .open = true };
    return write_opd(vm, &in->dst, k);
}

/* The stream of an opened file, NULL for anything else. */
static FILE *file_of(const Vm *vm, const Channel *ch) {
    return ch && ch >= &vm->ch[CH_FIRST] ? (ch->rd ? ch->rd : ch->wr) : NULL;
}

/* ФЭСМ (6, 0, k, r), docs/fesm.md: closes channel k. 0; 1 if it is not an opened file, and
   nothing has changed; 2 if it is closed but what it held could not be written. */
static ErrCode close_channel(Vm *vm, const Instr *in) {
    Channel *ch;
    ErrCode e;
    if ((e = channel_of(vm, in, &ch))) return e;
    FILE *f = file_of(vm, ch);
    if (!f) return write_opd(vm, &in->dst, 1);
    bool failed = ferror(f) != 0;
    failed = fclose(f) != 0 || failed;
    *ch = (Channel){0};
    return write_opd(vm, &in->dst, failed ? 2 : 0);
}

/* ФЭСМ (7, n, k, r), docs/fesm.md: the next transfer on channel k is at byte n from the
   start. 0, or 1 if it could not be done. */
static ErrCode move_channel(Vm *vm, const Instr *in) {
    uint64_t n = 0;
    Channel *ch;
    ErrCode e;
    if ((e = read_opd(vm, &in->a, &n)) || (e = channel_of(vm, in, &ch))) return e;
    FILE *f = file_of(vm, ch);
    if (!f || n > (uint64_t)LONG_MAX || fseek(f, (long)n, SEEK_SET) != 0) return write_opd(vm, &in->dst, 1);
    ch->in_final = 0;
    ch->in_bad = 0;
    ch->last = 0;
    return write_opd(vm, &in->dst, 0);
}

/* ФЭСМ (10, 0, k, r), operation code 8 written in octal, docs/fesm.md: the byte at which the next transfer on channel k will be,
   or a word of all ones if that cannot be told. */
static ErrCode tell_channel(Vm *vm, const Instr *in) {
    Channel *ch;
    ErrCode e;
    if ((e = channel_of(vm, in, &ch))) return e;
    FILE *f = file_of(vm, ch);
    long at = f ? ftell(f) : -1;
    return write_opd(vm, &in->dst, at < 0 ? vm->word_mask : (uint64_t)at);
}

static const char *arith_sign(const Vm *vm, char op) {
    switch (op) {
    case '+': return "+";
    case '-': return "-";
    case '*': return "×";
    case '/': return "/";
    }
    bad_ir(vm, "unknown arithmetic operator");
}

/* ФЭСМ: both operands and the result of + - × / lie in 0…2^arith_bits-1. */
static ErrCode arith(Vm *vm, char op, uint64_t a, uint64_t b, uint64_t *r) {
    uint64_t max = vm->arith_max;
    const char *s = arith_sign(vm, op);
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
        if (a < b) return fail(vm, R_NEGATIVE, "%" PRIu64 " - %" PRIu64 " is negative", a, b);
        *r = a - b;
        return E_OK;
    case '*':
        if (a != 0 && b > max / a)
            return fail(vm, R_ARITH_RANGE, "%" PRIu64 " × %" PRIu64 " exceeds the arithmetic range 0…%" PRIu64, a, b, max);
        *r = a * b;
        return E_OK;
    case '/':
        if (b == 0) return fail(vm, R_DIV_ZERO, "%" PRIu64 " / 0: division by zero", a);
        *r = a / b;
        return E_OK;
    }
    bad_ir(vm, "unknown arithmetic operator");
}

static ErrCode binary(Vm *vm, char op, uint64_t a, uint64_t b, uint64_t *r) {
    switch (op) {
    case '&': *r = a & b; return E_OK;
    case '|': *r = a | b; return E_OK;
    case '^': *r = a ^ b; return E_OK;
    default:  return arith(vm, op, a, b, r);
    }
}

static bool compare(const Vm *vm, char rel, uint64_t a, uint64_t b) {
    switch (rel) {
    case '<': return a < b;
    case '>': return a > b;
    case '=': return a == b;
    case 'n': return a != b;
    case 'l': return a <= b;
    case 'g': return a >= b;
    }
    bad_ir(vm, "unknown comparison");
}

/* ФЭСМ ∈: the value has no bits above the pattern and its masked bits lie in lo…hi. */
static bool member(const IrCodeSet *c, uint64_t v) {
    uint64_t m = v & c->mask;
    return v <= low_bits(c->nbits) && c->lo <= m && m <= c->hi;
}

/* The procedure whose body starts at entry. */
static uint32_t proc_at(const Vm *vm, uint32_t entry) {
    size_t lo = 0, hi = vm->p->nprocs;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (vm->p->procs[mid].entry < entry) lo = mid + 1;
        else hi = mid;
    }
    if (lo == vm->p->nprocs || vm->p->procs[lo].entry != entry) bad_ir(vm, "call target is not a procedure entry");
    return (uint32_t)lo;
}

/* LS §7.8: a transfer outside the body of the procedure on top of the return
   stack abandons that call. Sets *pc to target. */
static void transfer(Vm *vm, uint32_t *pc, uint32_t target) {
    while (vm->depth) {
        const IrProc *pr = &vm->p->procs[vm->stack[vm->depth - 1].proc];
        if (target >= pr->entry && target <= pr->end) break;
        vm->depth--;
    }
    *pc = target;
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
    case I_SHL: case I_SHR:
        if ((e = read_opd(vm, &in->a, &a)) || (e = read_opd(vm, &in->b, &b))) return e;
        if (b > vm->p->word_bits)
            return fail(vm, R_SHIFT_COUNT, "shift count %" PRIu64 " is larger than the %u-bit word", b, vm->p->word_bits);
        if (b == vm->p->word_bits) r = 0;
        else r = in->op == I_SHL ? (a << b) & vm->word_mask : a >> b;
        return write_opd(vm, &in->dst, r);
    case I_JUMP:
        transfer(vm, pc, in->target);
        return E_OK;
    case I_BR:
        if ((e = read_opd(vm, &in->a, &a)) || (e = read_opd(vm, &in->b, &b))) return e;
        if (compare(vm, in->sub, a, b)) transfer(vm, pc, in->target);
        return E_OK;
    case I_BR_IN:
        if ((e = read_opd(vm, &in->a, &a))) return e;
        if (in->aux >= vm->p->ncodesets) bad_ir(vm, "code set index out of range");
        if (member(&vm->p->codesets[in->aux], a) != (in->sub == 'n')) transfer(vm, pc, in->target);
        return E_OK;
    case I_CALL:
        if (vm->depth >= vm->o.max_call_depth)
            return fail(vm, R_CALL_DEPTH, "closed call nesting exceeds the limit of %u", vm->o.max_call_depth);
        vm->stack[vm->depth++] = (Frame){ *pc, proc_at(vm, in->target) };
        *pc = in->target;
        return E_OK;
    case I_RET:
        if (vm->depth == 0)
            return fail(vm, R_RETURN_WITHOUT_CALL, "end of a closed procedure reached without a call to return to");
        *pc = vm->stack[--vm->depth].ret;
        return E_OK;
    case I_STOP:
        return STOP_REACHED;
    case I_TRAP:
        if (in->aux == R_FELL_OFF_END)
            return fail(vm, R_FELL_OFF_END, "execution reached the end of the program without 'стоп'");
        if (in->aux == R_DATA_EXECUTED)
            return fail(vm, R_DATA_EXECUTED, "execution reached a data word; jump over a data block");
        return fail(vm, (ErrCode)in->aux, "trap %s", err_name((ErrCode)in->aux));
    case I_ADDR:
        if ((e = address_of(vm, &in->a, &a))) return e;
        return write_opd(vm, &in->dst, a);
    case I_ALLOC:
        return allocate(vm, in);
    case I_CMD:
        switch (in->aux) {
        case 1: return print_char(vm, in);
        case 2: return read_char(vm, in);
        case 3: return print_byte(vm, in);
        case 4: return read_byte(vm, in);
        case 5: return open_channel(vm, in);
        case 6: return close_channel(vm, in);
        case 7: return move_channel(vm, in);
        case 8: return tell_channel(vm, in);
        default: bad_ir(vm, "unknown machine command");
        }
    }
    bad_ir(vm, "unknown opcode");
}

ErrCode vm_run(Vm *vm, Diag *d) {
    const IrProgram *p = vm->p;
    uint64_t steps = 0;
    uint32_t pc = 0;
    vm->d = d;
    vm->depth = 0;
    vm->in = NULL;
    if (p->ninstrs == 0) bad_ir(vm, "no instructions");
    vm->in = p->instrs;
    vm->top = 0;
    ErrCode e = extend(vm, p->static_cells, "the program's static storage");
    if (!e) e = extend(vm, p->ndata, "the data area (stored texts and data words)");
    if (e) return e;
    for (size_t i = 0; i < p->ndata; i++) {
        vm->mem[p->static_cells + 1 + i] = p->data[i];
        vm->def[p->static_cells + 1 + i] = vm->word_mask;
    }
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
