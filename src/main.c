#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "backend.h"
#include "translate.h"

enum { EXIT_TRANSLATION = 1, EXIT_WRITE_ERROR = 2, EXIT_USAGE = 64 };

static const char usage_text[] =
    "usage: epsilon check  [options] FILE      translate and check; print nothing on success\n"
    "       epsilon run    [options] FILE      translate and execute\n"
    "       epsilon ir     [options] FILE      print the IR\n"
    "       epsilon tokens [--expanded] [options] FILE\n"
    "       epsilon --print-config [options]\n"
    "options: --profile NAME (default ФЭСМ)  --strict-1972  --backend NAME (default vm)\n"
    "         --dump A,B,...  --memory WORDS  --max-steps N  --extension ID\n";

static int usage(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fputs("epsilon: ", stderr);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    va_end(ap);
    fputs(usage_text, stderr);
    return EXIT_USAGE;
}

typedef enum { CMD_CHECK, CMD_RUN, CMD_IR, CMD_TOKENS } Command;

static const char *const command_names[] = { "check", "run", "ir", "tokens" };

typedef struct {
    bool print_config, strict, expanded;
    const char *command, *file, *profile, *backend, *dump, *memory, *max_steps, *extension;
} Args;

/* A decimal unsigned integer: digits only, no sign, no overflow. */
static bool parse_count(const char *s, uint64_t *out) {
    uint64_t v = 0;
    if (!*s) return false;
    for (; *s; s++) {
        if (*s < '0' || *s > '9') return false;
        unsigned digit = (unsigned)(*s - '0');
        if (v > (UINT64_MAX - digit) / 10) return false;
        v = v * 10 + digit;
    }
    *out = v;
    return true;
}

/* Options may appear anywhere; the first plain word is the subcommand, the second the FILE. */
static int parse_args(int argc, char **argv, Args *a) {
    *a = (Args){ .backend = "vm" };
    for (int i = 1; i < argc; i++) {
        const char *s = argv[i];
        const char **value = NULL;
        if (strcmp(s, "--print-config") == 0) { a->print_config = true; continue; }
        if (strcmp(s, "--strict-1972") == 0)  { a->strict = true; continue; }
        if (strcmp(s, "--expanded") == 0)     { a->expanded = true; continue; }
        if (strcmp(s, "--profile") == 0)        value = &a->profile;
        else if (strcmp(s, "--backend") == 0)   value = &a->backend;
        else if (strcmp(s, "--dump") == 0)      value = &a->dump;
        else if (strcmp(s, "--memory") == 0)    value = &a->memory;
        else if (strcmp(s, "--max-steps") == 0) value = &a->max_steps;
        else if (strcmp(s, "--extension") == 0) value = &a->extension;
        else if (s[0] == '-' && s[1] != '\0')   return usage("unknown option '%s'", s);
        if (value) {
            if (i + 1 == argc) return usage("option '%s' needs a value", s);
            *value = argv[++i];
        } else if (!a->command && !a->print_config) {
            a->command = s;
        } else if (!a->file && !a->print_config) {
            a->file = s;
        } else {
            return usage("unexpected argument '%s'", s);
        }
    }
    return 0;
}

/* Splits "A,B,C" into arena strings; an empty name is a usage error. */
static int split_dump(Arena *arena, const char *list, RunOpts *ro) {
    size_t n = 1;
    for (const char *s = list; *s; s++) n += *s == ',';
    const char **names = arena_alloc(arena, n * sizeof *names);
    const char *s = list;
    for (size_t i = 0; i < n; i++) {
        size_t len = strcspn(s, ",");
        if (len == 0) return usage("--dump: empty storage name in '%s'", list);
        names[i] = arena_strndup(arena, s, len);
        s += len + 1;
    }
    ro->dump = names;
    ro->ndump = n;
    return 0;
}

/* Reads at most one byte more than translate accepts, so an oversized file is E_SOURCE_TOO_BIG. */
static char *read_file(const char *path, size_t *n) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "epsilon: cannot open '%s': %s\n", path, strerror(errno));
        return NULL;
    }
    size_t cap = 65536, len = 0, limit = (size_t)TRANSLATE_SOURCE_MAX + 1;
    char *buf = malloc(cap);
    const char *why = buf ? NULL : "out of host memory";
    errno = 0;
    while (!why && len < limit) {
        if (len == cap) {
            cap = cap * 2 < limit ? cap * 2 : limit;
            char *grown = realloc(buf, cap);
            if (!grown) { why = "out of host memory"; break; }
            buf = grown;
        }
        /* cppcheck-suppress [pointerOutOfBoundsCond, nullPointerArithmeticOutOfMemory] -- the loop is not
           entered when malloc fails, and len < cap here */
        size_t want = cap - len, got = fread(buf + len, 1, want, f);
        len += got;
        if (got < want) break;
    }
    if (!why && ferror(f)) why = errno ? strerror(errno) : "read error";
    if (why) {
        fprintf(stderr, "epsilon: cannot read '%s': %s\n", path, why);
        free(buf);
        buf = NULL;
    }
    fclose(f);
    *n = len;
    return buf;
}

static void print_tokens(const TokenVec *v) {
    for (size_t i = 0; i < v->len && v->data[i].kind != T_EOF; i++) {
        const Token *t = &v->data[i];
        const char *q = t->kind == T_QUOTED ? "'" : "";
        printf("%lu:%lu %s %s%s%s\n", (unsigned long)t->loc.line, (unsigned long)t->loc.col,
               tok_name(t->kind), q, t->text, q);
    }
}

static void print_config(const Profile *p, bool profile_given, const Backend *b) {
    printf("specification: epsilon-1972-draft-0.1\n"
           "profile: %s%s\n"
           "extensions: (none)\n"
           "services: (none)\n"
           "libraries: (none)\n"
           "backend: %s\n", p->id, profile_given ? "" : " (default)", p->executable ? b->name : "(none)");
}

static int translate_file(const Args *a, Command cmd, const Selection *sel, const Backend *b, RunOpts *ro, Arena *arena) {
    if (a->dump) {
        int e = split_dump(arena, a->dump, ro);
        if (e) return e;
    }
    size_t n;
    char *src = read_file(a->file, &n);
    if (!src) return EXIT_USAGE;

    Diag d = { .file = a->file, .warn_out = stderr };
    Stage upto = cmd == CMD_CHECK ? STAGE_SEMA
               : cmd == CMD_TOKENS ? (a->expanded ? STAGE_EXPAND : STAGE_LEX)
               : STAGE_LOWER;
    Translation t;
    int status = 0;
    if (!translate(arena, &d, sel, src, n, a->strict, upto, &t)) {
        diag_print(&d, stderr);
        status = EXIT_TRANSLATION;
    } else if (cmd == CMD_TOKENS) {
        print_tokens(a->expanded ? &t.expanded.tokens : &t.tokens);
    } else if (cmd == CMD_IR) {
        ir_print(t.ir, stdout);
    } else if (cmd == CMD_RUN) {
        status = b->run(t.ir, ro, stdout, &d);
    }
    free(src);
    return status;
}

static int cli(int argc, char **argv, Arena *arena) {
    Args a;
    int e = parse_args(argc, argv, &a);
    if (e) return e;

    if (a.extension)
        return usage("unknown extension '%s': no extensions exist yet", a.extension);
    Selection sel = { .has_machine = a.profile != NULL };
    if (a.profile && !id_parse(arena, a.profile, &sel.machine)) return usage("unknown profile '%s'", a.profile);
    const Backend *b = backend_find(a.backend);
    if (!b) return usage("unknown backend '%s'", a.backend);

    if (a.print_config) {
        if (a.command) return usage("--print-config takes no subcommand or FILE");
        if (a.strict || a.expanded || a.dump || a.memory || a.max_steps)
            return usage("--print-config takes only --profile, --backend and --extension");
        const Profile *p = profile_find(a.profile ? a.profile : "ФЭСМ");
        if (!p) return usage("unknown profile '%s'", a.profile);
        print_config(p, a.profile != NULL, b);
        return 0;
    }

    if (!a.command) return usage("missing subcommand");
    size_t cmd = 0;
    while (cmd < sizeof command_names / sizeof command_names[0] && strcmp(command_names[cmd], a.command) != 0) cmd++;
    if (cmd == sizeof command_names / sizeof command_names[0]) return usage("unknown subcommand '%s'", a.command);
    if (!a.file) return usage("%s: missing FILE", a.command);
    if (a.expanded && cmd != CMD_TOKENS) return usage("--expanded applies only to 'tokens'");
    if ((a.dump || a.memory || a.max_steps) && cmd != CMD_RUN)
        return usage("--dump, --memory and --max-steps apply only to 'run'");

    RunOpts ro = { .vm = VM_DEFAULTS };
    if (a.memory && (!parse_count(a.memory, &ro.vm.memory_words) || ro.vm.memory_words == 0))
        return usage("--memory needs a positive decimal number of words, not '%s'", a.memory);
    if (a.max_steps && !parse_count(a.max_steps, &ro.vm.max_steps))
        return usage("--max-steps needs a decimal number, not '%s'", a.max_steps);

    return translate_file(&a, (Command)cmd, &sel, b, &ro, arena);
}

static int run_cli(int argc, char **argv) {
    Arena *arena = arena_new();
    int e = cli(argc, argv, arena);
    arena_free(arena);
    return e;
}

int main(int argc, char **argv) {
    int status = run_cli(argc, argv);
    if (fflush(stdout) != 0 || ferror(stdout)) {
        fputs("epsilon: write error on standard output\n", stderr);
        return EXIT_WRITE_ERROR;
    }
    return status;
}
