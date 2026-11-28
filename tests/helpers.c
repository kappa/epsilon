#include "helpers.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The arena of the last run stays alive until the next one, because `last`
   (its expansion chain), the returned token texts and the AST point into it. */
static Arena *last_arena, *sel_arena;
static Diag last;
static char out_buf[8192];
static const char *default_dirs[] = { "lib" };          /* where the files of the built-in features are */
static LibPath libs = { default_dirs, 1 };

static void release_last(void) { arena_free(last_arena); last_arena = NULL; }
static void release_sel(void) { arena_free(sel_arena); sel_arena = NULL; }

const Selection *t_sel(const char *machine) {
    static Selection s;
    if (!sel_arena) { sel_arena = arena_new(); atexit(release_sel); }
    s = (Selection){ .has_machine = machine != NULL, .libs = libs };
    if (machine && !id_parse(sel_arena, machine, &s.machine)) { fprintf(stderr, "helpers: '%s' is not an id\n", machine); abort(); }
    return &s;
}

void t_libs(const char **dirs, size_t n) { libs = (LibPath){ dirs, n }; }

/* Translates src into a fresh arena, recording the outcome in `last`. */
static bool run(const char *src, const char *machine, bool strict, Stage upto, Translation *t) {
    const Selection *s = t_sel(machine);
    if (last_arena) release_last();
    else atexit(release_last);
    last_arena = arena_new();
    last = (Diag){0};
    diag_add_file(&last, last_arena, "test.eps");
    return translate(last_arena, &last, s, src, strlen(src), strict, upto, t);
}

/* Joins one string per token up to T_EOF into out_buf. */
static const char *join(const TokenVec *v, const char *(*text)(const Token *, char *, size_t)) {
    char tmp[512];
    size_t used = 0; out_buf[0] = '\0';
    for (size_t i = 0; i < v->len && v->data[i].kind != T_EOF && used < sizeof out_buf; i++)
        used += (size_t)snprintf(out_buf + used, sizeof out_buf - used, "%s%s", i ? " " : "",
                                 text(&v->data[i], tmp, sizeof tmp));
    return out_buf;
}

static const char *kind_text(const Token *t, char *buf, size_t n) { (void)buf; (void)n; return tok_name(t->kind); }

static const char *source_text(const Token *t, char *buf, size_t n) {
    if (t->kind != T_QUOTED) return t->text;
    snprintf(buf, n, "'%s'", t->text);
    return buf;
}

ErrCode t_err(const char *src, const char *machine, Stage upto) {
    Translation t;
    run(src, machine, false, upto, &t);
    return last.code;
}

ErrCode t_err_strict(const char *src, Stage upto) {
    Translation t;
    run(src, "ФЭСМ", true, upto, &t);
    return last.code;
}

const char *t_kinds(const char *src, bool strict) {
    Translation t;
    if (!run(src, "ФЭСМ", strict, STAGE_LEX, &t)) return err_name(last.code);
    return join(&t.tokens, kind_text);
}

const char *t_expanded(const char *src) {
    Translation t;
    if (!run(src, "ФЭСМ", false, STAGE_EXPAND, &t)) return err_name(last.code);
    return join(&t.expanded.tokens, source_text);
}

Program *t_parse(const char *src) {
    Translation t;
    if (!run(src, "ФЭСМ", false, STAGE_PARSE, &t)) return NULL;
    return t.ast;
}

const Sema *t_sema(const char *src) {
    Translation t;
    if (!run(src, "ФЭСМ", false, STAGE_SEMA, &t)) return NULL;
    return t.sema;
}

/* Address of the storage named by the len bytes at name, as --dump finds it; aborts if there is none. */
static uint64_t sym_addr(const IrProgram *p, const char *name, size_t len) {
    for (size_t i = 0; i < p->nsyms; i++)
        if (!p->syms[i].hidden && strlen(p->syms[i].name) == len && memcmp(p->syms[i].name, name, len) == 0) return p->syms[i].addr;
    fprintf(stderr, "helpers: no storage named '%.*s'\n", (int)len, name);
    abort();
}

ErrCode t_run_with(const char *src, VmOpts o, const char *names, uint64_t *vals) {
    Translation t;
    if (!run(src, "ФЭСМ", false, STAGE_LOWER, &t)) return last.code;
    Vm *vm = vm_new(t.ir, o);
    ErrCode code = vm_run(vm, &last);
    for (size_t i = 0; *names; i++) {
        size_t len = strcspn(names, ",");
        if (!vm_peek(vm, sym_addr(t.ir, names, len), &vals[i])) vals[i] = UINT64_MAX;
        names += len + (names[len] == ',');
    }
    vm_free(vm);
    return code;
}

ErrCode t_run(const char *src, const char *names, uint64_t *vals) { return t_run_with(src, VM_DEFAULTS, names, vals); }

ErrCode t_run_out(const char *src, const char *names, uint64_t *vals, char *out, size_t n) {
    VmOpts o = VM_DEFAULTS;
    if (!(o.out = tmpfile())) { perror("helpers: tmpfile"); abort(); }
    ErrCode code = t_run_with(src, o, names, vals);
    rewind(o.out);
    if (n > 0) out[fread(out, 1, n - 1, o.out)] = '\0';
    fclose(o.out);
    return code;
}

ErrCode t_run_io(const char *src, const char *input, size_t n_in, const char *names, uint64_t *vals, char *out, size_t n) {
    return t_run_io_with(src, VM_DEFAULTS, input, n_in, names, vals, out, n);
}

ErrCode t_run_io_with(const char *src, VmOpts o, const char *input, size_t n_in, const char *names, uint64_t *vals, char *out, size_t n) {
    if (!(o.out = tmpfile()) || !(o.in = tmpfile())) { perror("helpers: tmpfile"); abort(); }
    fwrite(input, 1, n_in, o.in);
    rewind(o.in);
    ErrCode code = t_run_with(src, o, names, vals);
    rewind(o.out);
    if (n > 0) out[fread(out, 1, n - 1, o.out)] = '\0';
    fclose(o.out);
    fclose(o.in);
    return code;
}

ErrCode t_warn(void) { return last.warnings ? last.warn_code : E_OK; }
SrcLoc t_warn_loc(void) { return last.warn_loc; }
int t_warns(void) { return last.warnings; }
SrcLoc t_loc(void) { return last.loc; }

const char *t_msg(void) { return last.msg; }
