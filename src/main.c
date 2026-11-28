/* POSIX reserves this name for the application to define, before any header. */
/* NOLINTNEXTLINE(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp) */
#define _POSIX_C_SOURCE 200809L

#include <inttypes.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "backend.h"
#include "library.h"
#include "translate.h"

enum { EXIT_TRANSLATION = 1, EXIT_WRITE_ERROR = 2, EXIT_USAGE = 64 };

static const char usage_text[] =
    "usage: epsilon check  [options] FILE      translate and check; print nothing on success\n"
    "       epsilon run    [options] FILE      translate and execute\n"
    "       epsilon ir     [--lines] [options] FILE      print the IR, marked with the file each part comes from; --lines: with each line\n"
    "       epsilon tokens [--expanded] [options] FILE\n"
    "       epsilon --print-config [options] [FILE]\n"
    "options: --machine ID (default ФЭСМ)  --need ID  --library-path DIR  --strict-1972\n"
    "         --backend NAME (default: the machine's)  --dump A,B,...  --memory WORDS  --max-steps N\n"
    "         --undecodable replace|stop (default replace: input that is not a character reads as U+FFFD)\n"
    "         library directories: each --library-path, then $EPSILON_LIB (colon-separated), then " EPSILON_LIBDIR "\n";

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

typedef enum { CMD_CHECK, CMD_RUN, CMD_IR, CMD_TOKENS } Subcommand;

static const char *const command_names[] = { "check", "run", "ir", "tokens" };

typedef struct {
    bool print_config, strict, expanded, lines;
    const char *words[2], *machine, *backend, *dump, *memory, *max_steps, *undecodable;
    const char **needs, **libs; size_t nwords, nneeds, nlibs;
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

/* Options may appear anywhere; at most two plain words (subcommand and FILE) are kept. */
static int parse_args(int argc, char **argv, Arena *arena, Args *a) {
    *a = (Args){ .needs = arena_alloc(arena, (size_t)argc * sizeof *a->needs),
                 .libs = arena_alloc(arena, (size_t)argc * sizeof *a->libs) };
    for (int i = 1; i < argc; i++) {
        const char *s = argv[i];
        const char **value = NULL;
        if (strcmp(s, "--print-config") == 0) { a->print_config = true; continue; }
        if (strcmp(s, "--strict-1972") == 0)  { a->strict = true; continue; }
        if (strcmp(s, "--expanded") == 0)     { a->expanded = true; continue; }
        if (strcmp(s, "--lines") == 0)        { a->lines = true; continue; }
        if (strcmp(s, "--machine") == 0)        value = &a->machine;
        else if (strcmp(s, "--need") == 0)      value = &a->needs[a->nneeds++];
        else if (strcmp(s, "--library-path") == 0) value = &a->libs[a->nlibs++];
        else if (strcmp(s, "--backend") == 0)   value = &a->backend;
        else if (strcmp(s, "--dump") == 0)      value = &a->dump;
        else if (strcmp(s, "--memory") == 0)    value = &a->memory;
        else if (strcmp(s, "--max-steps") == 0) value = &a->max_steps;
        else if (strcmp(s, "--undecodable") == 0) value = &a->undecodable;
        else if (s[0] == '-' && s[1] != '\0')   return usage("unknown option '%s'", s);
        if (value) {
            if (i + 1 == argc) return usage("option '%s' needs a value", s);
            *value = argv[++i];
        } else if (a->nwords < 2) {
            a->words[a->nwords++] = s;
        } else {
            return usage("unexpected argument '%s'", s);
        }
    }
    return 0;
}

/* Fills sel from --machine, --need, --library-path and EPSILON_LIB; an argument that is not an id,
   or an empty --library-path, is a usage error. */
static int make_selection(Arena *arena, const Args *a, Selection *sel) {
    *sel = (Selection){ .has_machine = a->machine != NULL, .nneeds = a->nneeds,
                        .needs = arena_alloc(arena, (a->nneeds ? a->nneeds : 1) * sizeof *sel->needs),
                        .libs = libpath_build(arena, a->libs, a->nlibs, getenv("EPSILON_LIB"), EPSILON_LIBDIR) };
    if (a->machine && !id_parse(arena, a->machine, &sel->machine))
        return usage("--machine: '%s' is not an id", a->machine);
    for (size_t i = 0; i < a->nneeds; i++)
        if (!id_parse(arena, a->needs[i], &sel->needs[i])) return usage("--need: '%s' is not an id", a->needs[i]);
    for (size_t i = 0; i < a->nlibs; i++)
        if (!*a->libs[i]) return usage("--library-path needs a directory, not an empty string");
    if (a->nneeds && a->strict) return usage("--need cannot be combined with --strict-1972");
    return 0;
}

/* Splits "A,B,C" into arena strings, without the spaces inside names; an empty name is a usage error. */
static int split_dump(Arena *arena, const char *list, RunOpts *ro) {
    size_t n = 1;
    for (const char *s = list; *s; s++) n += *s == ',';
    const char **names = arena_alloc(arena, n * sizeof *names);
    const char *s = list;
    for (size_t i = 0; i < n; i++) {
        size_t len = strcspn(s, ",");
        if (len == 0) return usage("--dump: empty storage name in '%s'", list);
        char *name = arena_strndup(arena, s, len), *w = name;
        for (const char *r = name; *r; r++)
            if (*r != ' ') *w++ = *r;                    /* spaces inside a name mean nothing */
        *w = '\0';
        if (w == name) return usage("--dump: empty storage name in '%s'", list);
        names[i] = name;
        s += len + 1;
    }
    ro->dump = names;
    ro->ndump = n;
    return 0;
}

static char *read_file(Arena *arena, const char *path, size_t *n) {
    const char *why;
    char *src = source_read(arena, path, n, &why);
    if (!src) fprintf(stderr, "epsilon: %s: %s\n", path, why);
    return src;
}

/* LINE:COL, after the file's path as diagnostics give it for a needed file's token. */
static void print_tokens(const Diag *d, const TokenVec *v) {
    for (size_t i = 0; i < v->len && v->data[i].kind != T_EOF; i++) {
        const Token *t = &v->data[i];
        const char *q = t->kind == T_QUOTED ? "'" : t->kind == T_STRING ? "\"" : "";
        if (t->loc.file != 0) printf("%s:", diag_file_name(d, t->loc.file));
        printf("%" PRIu32 ":%" PRIu32 " %s %s%s%s\n", t->loc.line, t->loc.col,
               tok_name(t->kind), q, t->text, q);
    }
}

static void print_features(Arena *arena, const char *label, const Config *c, FeatureKind kind) {
    printf("%s:", label);
    size_t shown = 0;
    for (size_t i = 0; i < c->nfeatures; i++) {
        if (c->features[i]->kind != kind) continue;
        printf("%s%s", shown++ ? ", " : " ", feature_id(arena, c->features[i]));
    }
    printf("%s\n", shown ? "" : " (none)");
}

static void print_libraries(const Config *c) {
    printf("libraries:");
    size_t shown = 0;
    for (size_t i = 0; i < c->nneeded; i++) {
        const Needed *n = &c->needed[i];
        printf("%s%s", shown++ ? ", " : " ", n->name);
        if (n->has_version) printf("-%u", n->version);
        printf(" (%s%s%s)", n->path, n->needed_by ? "; needed by " : "", n->needed_by ? n->needed_by : "");
    }
    printf("%s\n", shown ? "" : " (none)");
}

static void print_config(Arena *arena, const Config *c, const Backend *b) {
    printf("language: %s-%u\n", c->language, c->language_version);
    printf("machine: %s%s\n", c->machine->id, c->machine_default ? " (default)" : "");
    print_features(arena, "extensions", c, FK_EXTENSION);
    print_features(arena, "services", c, FK_SERVICE);
    print_libraries(c);
    printf("backend: %s\n", b ? b->name : "(none)");
}

/* The backend --backend names, or the machine's default; NULL if the machine has none.
   A --backend that does not implement the machine is a usage error. */
static int pick_backend(const Args *a, const Config *c, const Backend **b) {
    *b = backend_find(c->machine, a->backend);
    if (a->backend && !*b) return usage("--backend: '%s' is not a backend of machine %s", a->backend, c->machine->id);
    return 0;
}

/* Resolves the header of file (an empty source without one) with sel and prints the configuration. */
static int show_config(const Args *a, const char *file, const Selection *sel, Arena *arena) {
    size_t n = 0;
    char *src = file ? read_file(arena, file, &n) : NULL;
    if (file && !src) return EXIT_USAGE;
    Diag d = { .warn_out = stderr };
    diag_add_file(&d, arena, file ? file : "command line");
    Translation t;
    int status = 0;
    const Backend *b = NULL;
    if (!translate(arena, &d, sel, src ? src : "", n, a->strict, STAGE_HEADER, &t)) {
        diag_print(&d, stderr);
        status = EXIT_TRANSLATION;
    } else if (!(status = pick_backend(a, &t.config, &b))) {
        print_config(arena, &t.config, b);
    }
    return status;
}

static int translate_file(const Args *a, const char *file, Subcommand cmd, const Selection *sel,
                          RunOpts *ro, Arena *arena) {
    if (a->dump) {
        int e = split_dump(arena, a->dump, ro);
        if (e) return e;
    }
    size_t n;
    char *src = read_file(arena, file, &n);
    if (!src) return EXIT_USAGE;

    Diag d = { .warn_out = stderr };
    diag_add_file(&d, arena, file);
    Stage upto = cmd == CMD_CHECK ? STAGE_SEMA
               : cmd == CMD_TOKENS ? (a->expanded ? STAGE_EXPAND : STAGE_LEX)
               : STAGE_LOWER;
    Translation t;
    const Backend *b = NULL;
    bool ok = translate(arena, &d, sel, src, n, a->strict, upto, &t);
    int status = 0;
    if ((cmd == CMD_RUN || cmd == CMD_IR) && t.config.machine)   /* resolved, even if a later stage failed */
        status = pick_backend(a, &t.config, &b);
    if (status) {
        /* a usage error; the translation's own error, if any, is not printed */
    } else if (!ok) {
        diag_print(&d, stderr);
        status = EXIT_TRANSLATION;
    } else if (cmd == CMD_TOKENS) {
        print_tokens(&d, a->expanded ? &t.expanded.tokens : &t.tokens);
    } else if (cmd == CMD_IR) {
        ir_print(t.ir, &d, a->lines, stdout);
    } else if (cmd == CMD_RUN) {
        /* NOLINTNEXTLINE(clang-analyzer-core.NullDereference) -- lower succeeded, so the machine has a default backend, and pick_backend set b */
        status = b->run(t.ir, ro, stdout, &d);
    }
    return status;
}

static size_t find_command(const char *word) {
    size_t cmd = 0;
    while (cmd < sizeof command_names / sizeof command_names[0] && strcmp(command_names[cmd], word) != 0) cmd++;
    return cmd;
}

static int cli(int argc, char **argv, Arena *arena) {
    Args a;
    int e = parse_args(argc, argv, arena, &a);
    if (e) return e;
    Selection sel;
    e = make_selection(arena, &a, &sel);
    if (e) return e;
    const size_t ncommands = sizeof command_names / sizeof command_names[0];

    if (a.print_config) {
        if (a.nwords == 2 || (a.nwords == 1 && find_command(a.words[0]) < ncommands))
            return usage("--print-config takes no subcommand");
        if (a.expanded || a.lines || a.dump || a.memory || a.max_steps || a.undecodable)
            return usage("--print-config takes only --machine, --need, --library-path, --backend and --strict-1972");
        return show_config(&a, a.nwords ? a.words[0] : NULL, &sel, arena);
    }

    if (!a.nwords) return usage("missing subcommand");
    const char *command = a.words[0];
    size_t cmd = find_command(command);
    if (cmd == ncommands) return usage("unknown subcommand '%s'", command);
    if (a.nwords < 2) return usage("%s: missing FILE", command);
    if (a.expanded && cmd != CMD_TOKENS) return usage("--expanded applies only to 'tokens'");
    if (a.lines && cmd != CMD_IR) return usage("--lines applies only to 'ir'");
    if ((a.dump || a.memory || a.max_steps || a.undecodable) && cmd != CMD_RUN)
        return usage("--dump, --memory, --max-steps and --undecodable apply only to 'run'");

    RunOpts ro = { .vm = VM_DEFAULTS };
    if (a.memory && (!parse_count(a.memory, &ro.vm.memory_words) || ro.vm.memory_words == 0))
        return usage("--memory needs a positive decimal number of words, not '%s'", a.memory);
    if (a.max_steps && !parse_count(a.max_steps, &ro.vm.max_steps))
        return usage("--max-steps needs a decimal number, not '%s'", a.max_steps);

    if (a.undecodable && strcmp(a.undecodable, "replace") != 0 && strcmp(a.undecodable, "stop") != 0)
        return usage("--undecodable needs 'replace' or 'stop', not '%s'", a.undecodable);
    ro.vm.undecodable_stops = a.undecodable && strcmp(a.undecodable, "stop") == 0;

    return translate_file(&a, a.words[1], (Subcommand)cmd, &sel, &ro, arena);
}

static int run_cli(int argc, char **argv) {
    Arena *arena = arena_new();
    int e = cli(argc, argv, arena);
    arena_free(arena);
    return e;
}

int main(int argc, char **argv) {
#ifdef SIGPIPE
    /* A closed pipe is then a write error on stdout, which the printer reports to the program. */
    signal(SIGPIPE, SIG_IGN);
#endif
    int status = run_cli(argc, argv);
    if (fflush(stdout) != 0 || ferror(stdout)) {
        fputs("epsilon: write error on standard output\n", stderr);
        return EXIT_WRITE_ERROR;
    }
    return status;
}
