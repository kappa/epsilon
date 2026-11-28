#include "diag.h"

#include <stdarg.h>
#include <string.h>

#define ERR_NAME_ITEM(name) #name,
static const char *const err_names[] = { ERR_CODES(ERR_NAME_ITEM) };
#undef ERR_NAME_ITEM

const char *err_name(ErrCode code) {
    if ((size_t)code >= sizeof err_names / sizeof err_names[0]) return "E_UNKNOWN";
    return err_names[code];
}

static const char *class_word(ErrCode code) {
    switch (err_name(code)[0]) {
    case 'M': return "machine error";
    case 'R': return "runtime failure";
    case 'W': return "warning";
    default:  return "error";
    }
}

uint32_t diag_add_file(Diag *d, Arena *a, const char *path) {
    VEC_PUSH(a, d->files, path);
    return (uint32_t)(d->files.len - 1);
}

const char *diag_path(Arena *a, const char *path) {
    static const char hex[] = "0123456789ABCDEF";
    size_t n = strlen(path);
    const char *end = path + n;
    char *out = arena_alloc(a, 4 * n + 1), *o = out;
    for (const char *p = path; p < end;) {
        uint32_t cp;
        int k = utf8_decode(p, end, &cp);
        if (k) { memcpy(o, p, (size_t)k); o += k; p += k; continue; }
        unsigned char b = (unsigned char)*p++;
        *o++ = '\\'; *o++ = 'x'; *o++ = hex[b >> 4]; *o++ = hex[b & 15];
    }
    *o = '\0';
    return out;
}

const char *diag_file_name(const Diag *d, uint32_t file) {
    return file < d->files.len ? d->files.data[file] : "?";
}

enum { MAX_NOTES = 8 };   /* expansion notes printed before the rest are summarised */

static void print_record(const Diag *d, FILE *out, ErrCode code, SrcLoc loc, const char *msg) {
    if (loc.line == 0) {   /* from a command-line option: no source position */
        fprintf(out, "command line: %s[%s]: %s\n", class_word(code), err_name(code), msg);
        return;
    }
    fprintf(out, "%s:%lu:%lu: %s[%s]: %s\n", diag_file_name(d, loc.file), (unsigned long)loc.line,
            (unsigned long)loc.col, class_word(code), err_name(code), msg);
    size_t steps = 0;
    const Expansion *first_unprinted = NULL;
    for (uint32_t i = loc.exp; i != 0 && i < d->exps.len && steps < d->exps.len; i = d->exps.data[i].call.exp) {
        const Expansion *e = &d->exps.data[i];
        if (steps++ == MAX_NOTES) first_unprinted = e;
        if (steps > MAX_NOTES) continue;
        fprintf(out, "%s:%lu:%lu: note: in expansion of %s '%s'\n", diag_file_name(d, e->call.file),
                (unsigned long)e->call.line, (unsigned long)e->call.col, e->construct ? "the construct" : "open procedure", e->macro);
    }
    if (first_unprinted)
        fprintf(out, "%s:%lu:%lu: note: … and %zu more expansion level%s\n", diag_file_name(d, first_unprinted->call.file),
                (unsigned long)first_unprinted->call.line, (unsigned long)first_unprinted->call.col,
                steps - MAX_NOTES, steps - MAX_NOTES == 1 ? "" : "s");
}

/* Names are shown as written: drops each NAME_MARK and the file index after it. */
static void unmark(char *s) {
    char *out = s;
    for (const char *p = s; *p;) {
        if ((unsigned char)*p != NAME_MARK) { *out++ = *p++; continue; }
        for (p++; *p >= '0' && *p <= '9'; p++) {}
    }
    *out = '\0';
}

static void record(Diag *d, ErrCode code, SrcLoc loc, const char *fmt, va_list ap) {
    d->code = code;
    d->loc = loc;
    vsnprintf(d->msg, sizeof d->msg, fmt, ap);
    unmark(d->msg);
}

void diag_fail(Diag *d, ErrCode code, SrcLoc loc, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    record(d, code, loc, fmt, ap);
    va_end(ap);
    longjmp(d->jb, 1);
}

void diag_set(Diag *d, ErrCode code, SrcLoc loc, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    record(d, code, loc, fmt, ap);
    va_end(ap);
}

void diag_warn(Diag *d, ErrCode code, SrcLoc loc, const char *fmt, ...) {
    d->warnings++;
    d->warn_code = code;
    d->warn_loc = loc;
    if (!d->warn_out) return;
    char msg[sizeof d->msg];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    unmark(msg);
    print_record(d, d->warn_out, code, loc, msg);
}

bool diag_joined(const Diag *d, SrcLoc loc) {
    for (size_t i = 0; i < d->joins.len; i++) {
        const SrcLoc *j = &d->joins.data[i];
        if (j->line == loc.line && j->col == loc.col && j->file == loc.file) return true;
    }
    return false;
}

void diag_print(const Diag *d, FILE *out) {
    if (d->code == E_OK) return;
    print_record(d, out, d->code, d->loc, d->msg);
}
