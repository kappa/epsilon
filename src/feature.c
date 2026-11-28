#include "feature.h"

#include <stdio.h>
#include <string.h>

const Feature feature_table[] = { { "строки", 1, FK_EXTENSION }, { "ВводВывод", 1, FK_EXTENSION } };
const size_t feature_count = sizeof feature_table / sizeof feature_table[0];

static const char LANGUAGE[] = "Эпсилон";
enum { LANGUAGE_VERSION = 1972 };

_Noreturn static void unknown(Diag *d, const char *what, const Id *id, const char *near) {
    diag_fail(d, E_FEATURE_UNKNOWN, id->loc, "unknown %s '%s'%s%s%s", what, id->name,
              near ? " — did you mean '" : "", near ? near : "", near ? "'?" : "");
}

_Noreturn static void no_version(Diag *d, const char *what, const Id *id) {
    diag_fail(d, E_FEATURE_UNKNOWN, id->loc, "%s '%s' is not available at version %u", what, id->name, id->version);
}

static void check_language(Diag *d, const Id *id) {
    if (strcmp(id->name, LANGUAGE) != 0) unknown(d, "language", id, name_fold_equal(id->name, LANGUAGE) ? LANGUAGE : NULL);
    if (id->has_version && id->version != LANGUAGE_VERSION) no_version(d, "language", id);
}

static const Machine *find_machine(Diag *d, const Id *id) {
    const Machine *machine = machine_find(id->name);
    if (!machine) {
        const char *near = NULL;
        for (size_t i = 0; i < machine_count && !near; i++)
            if (name_fold_equal(id->name, machine_table[i].name)) near = machine_table[i].name;
        unknown(d, "machine", id, near);
    }
    if (id->has_version && id->version != machine->version) no_version(d, "machine", id);
    return machine;
}

/* Without a version, the first row of that name. NULL if no row has the name; *near is then
   a row's name that equals it apart from case, or NULL. */
static const Feature *find_feature(Diag *d, const Id *id, const Feature *t, size_t n, const char **near) {
    *near = NULL;
    bool named = false;
    for (size_t i = 0; i < n; i++) {
        if (strcmp(t[i].name, id->name) != 0) {
            if (!*near && name_fold_equal(id->name, t[i].name)) *near = t[i].name;
            continue;
        }
        named = true;
        if (!id->has_version || t[i].version == id->version) return &t[i];
    }
    if (named) no_version(d, "feature", id);
    return NULL;
}

typedef struct {
    Arena *a; Diag *d; const LibPath *libs; const Machine *machine;
    const Feature *table; size_t ntable;
    struct { FileKey *data; size_t len, cap; } chain;        /* files being loaded, outermost first */
    unsigned depth;                                          /* needed files being loaded */
    struct { Needed *data; size_t len, cap; } needed;        /* loaded, in splice order */
    struct { FileKey *data; size_t len, cap; } keys;         /* of needed, index for index */
} Loader;

enum { NEED_DEPTH_MAX = 256 };

static const Feature **resolve_needs(Loader *, const Header *, const Selection *, size_t *nout, const char *by);
static const Feature **with_own(Arena *, const Feature **, size_t *n, const Feature *own);

static bool same_file(FileKey x, FileKey y) { return x.dev == y.dev && x.ino == y.ino; }

static const Id *entry_id(const Header *h, HeaderWord w) {
    for (size_t i = 0; i < h->nentries; i++)
        if (h->entries[i].word == w) return &h->entries[i].items[0].id;
    return NULL;
}

_Noreturn static void no_file(Loader *L, const Id *id, const char *by, const char *near, const char *odd, bool built_in) {
    size_t len = 1, ndirs = L->libs->ndirs;
    const char **shown = arena_alloc(L->a, (ndirs + 1) * sizeof *shown);
    for (size_t i = 0; i < ndirs; i++) len += strlen(shown[i] = diag_path(L->a, L->libs->dirs[i])) + 2;
    char *dirs = arena_alloc(L->a, len);
    for (size_t i = 0, used = 0; i < ndirs; i++)
        used += (size_t)snprintf(dirs + used, len - used, "%s%s", i ? ", " : "", shown[i]);
    ErrCode code = by ? E_FEATURE_DEPENDENCY : E_FEATURE_UNKNOWN;
    const char *q = by ? "'" : "", *who = by ? by : "", *needs = by ? "' needs " : "";
    const char *hint1 = near ? " — did you mean '" : "", *hint = near ? near : "", *hint2 = near ? "'?" : "";
    if (built_in)
        diag_fail(L->d, E_LIBRARY, id->loc, "%s%s%sfeature '%s' is built in, but its file '%s.eps' or '%s.эпс' is %s%s",
                  q, who, needs, id->name, id->name, id->name, odd ? "not a regular file: " : ndirs ? "not in " : "missing: there is no library directory to search",
                  odd ? diag_path(L->a, odd) : dirs);
    if (odd)
        diag_fail(L->d, code, id->loc, "%s%s%sunknown feature '%s': not built in, and '%s' is not a regular file%s%s%s",
                  q, who, needs, id->name, diag_path(L->a, odd), hint1, hint, hint2);
    diag_fail(L->d, code, id->loc, "%s%s%sunknown feature '%s': not built in, and no file '%s.eps' or '%s.эпс' %s%s%s%s%s",
              q, who, needs, id->name, id->name, id->name, L->libs->ndirs ? "in " : "with no library directory to search", dirs,
              hint1, hint, hint2);
}

/* A file found for `нужно X-N` must declare библиотека X-N. */
static void check_version(Arena *a, Diag *d, const Id *id, const Needed *n) {
    if (!id->has_version || (n->has_version && n->version == id->version)) return;
    if (n->has_version)
        diag_fail(d, E_FEATURE_UNKNOWN, id->loc, "'%s' is version %u in '%s', not %u", id->name, n->version,
                  diag_path(a, n->path), id->version);
    diag_fail(d, E_FEATURE_UNKNOWN, id->loc, "'%s' has no entry 'библиотека', so it can be needed only without a version",
              diag_path(a, n->path));
}

static void load(Loader *L, const Id *id, const Feature *f, const char *path, FileKey key, const char *by) {
    Arena *a = L->a;
    Diag *d = L->d;
    size_t len;
    const char *why;
    const char *src = library_read(a, path, &len, &why);
    if (!src) diag_fail(d, E_LIBRARY, id->loc, "cannot read '%s': %s", diag_path(a, path), why);
    Needed n = { .name = id->name, .path = path, .needed_by = by, .file = diag_add_file(d, a, path) };
    TokenVec toks = lex(a, d, src, len, false, n.file);
    const Token *t = toks.data;
    Header h = header_parse(a, d, toks, false);
    if (t[h.body].kind != T_BEGIN)
        diag_fail(d, E_SYNTAX, t[0].loc, "expected 'начало', found '%s'", t[0].kind == T_EOF ? "the end of the file" : t[0].text);
    size_t last = toks.len - 1;   /* T_EOF, after t[h.body] */
    if (last < 3 || t[last - 1].kind != T_STAR || t[last - 2].kind != T_END)
        diag_fail(d, E_SYNTAX, t[last - 1].loc, "a needed file must end with 'конец*'");
    TokenVec body = join_spaced(a, d, t + h.body + 1, last - 2 - (h.body + 1), false);
    n.body = body.data;
    n.nbody = body.len;
    n.end = t[last - 2].loc;

    library_entry_check(a, d, &h, path);
    const Id *lib = entry_id(&h, HE_LIBRARY), *machine = entry_id(&h, HE_MACHINE), *language = entry_id(&h, HE_LANGUAGE);
    if (lib) { n.has_version = true; n.version = lib->version; }
    if (f && (!lib || lib->version != f->version || !entry_id(&h, HE_DESCRIPTION)))
        diag_fail(d, E_LIBRARY, lib ? lib->loc : t[0].loc, "'%s' is the file of the built-in feature '%s': it must have the entries "
                  "'библиотека %s-%u' and 'описание'", diag_path(a, path), f->name, f->name, f->version);
    check_version(a, d, id, &n);
    if (machine && (strcmp(machine->name, L->machine->name) != 0 || (machine->has_version && machine->version != L->machine->version))) {
        char version[16] = "";
        if (machine->has_version) snprintf(version, sizeof version, "-%u", machine->version);
        diag_fail(d, E_FEATURE_CONFLICT, id->loc, "'%s' is written for machine '%s%s', the program for '%s'",
                  diag_path(a, path), machine->name, version, L->machine->id);
    }
    if (language && (strcmp(language->name, LANGUAGE) != 0 || (language->has_version && language->version != LANGUAGE_VERSION))) {
        char version[16] = "";
        if (language->has_version) snprintf(version, sizeof version, "-%u", language->version);
        diag_fail(d, E_FEATURE_CONFLICT, id->loc, "'%s' is written in language '%s%s', the program in '%s-%u'",
                  diag_path(a, path), language->name, version, LANGUAGE, (unsigned)LANGUAGE_VERSION);
    }

    VEC_PUSH(a, L->chain, key);
    L->depth++;
    n.features = with_own(a, resolve_needs(L, &h, NULL, &n.nfeatures, id->name), &n.nfeatures, f);
    L->depth--;
    L->chain.len--;
    VEC_PUSH(a, L->needed, n);
    VEC_PUSH(a, L->keys, key);
}

/* The built-in feature id names, or NULL if none does; the file of that name is loaded,
   and a built-in feature must have one (docs/program-header.md, "A feature in two parts").
   by: the name of the needed file whose header has id, NULL for the program. */
static const Feature *need(Loader *L, const Id *id, const char *by) {
    const char *near, *hint, *odd;
    const Feature *f = find_feature(L->d, id, L->table, L->ntable, &near);
    const char *path = library_find(L->a, L->libs, id->name, &hint, &odd);
    if (!path) no_file(L, id, by, f ? NULL : near ? near : hint, odd, f != NULL);
    FileKey key;
    if (!file_key(path, &key)) diag_fail(L->d, E_LIBRARY, id->loc, "cannot read '%s'", diag_path(L->a, path));
    for (size_t i = 0; i < L->chain.len; i++)
        if (same_file(L->chain.data[i], key))
            diag_fail(L->d, E_FEATURE_DEPENDENCY, id->loc, "'%s' is already being loaded: needing it here makes a cycle",
                      diag_path(L->a, path));
    for (size_t i = 0; i < L->keys.len; i++)
        if (same_file(L->keys.data[i], key)) {
            const Needed *n = &L->needed.data[i];
            if (n->has_version && strcmp(n->name, id->name) != 0)   /* its библиотека entry names n->name */
                diag_fail(L->d, E_LIBRARY, id->loc, "'%s' is the file '%s', whose entry 'библиотека' names '%s'; "
                          "it belongs in '%s.eps' or '%s.эпс'", diag_path(L->a, path), diag_path(L->a, n->path), n->name, n->name, n->name);
            check_version(L->a, L->d, id, n);
            return f;
        }
    if (L->depth >= NEED_DEPTH_MAX)
        diag_fail(L->d, E_FEATURE_DEPENDENCY, id->loc, "needing '%s' here makes files needed more than %u levels deep",
                  diag_path(L->a, path), (unsigned)NEED_DEPTH_MAX);
    load(L, id, f, path, key, by);
    return f;
}

typedef struct { const Feature *f; Id id; } Mention;

/* The file of a built-in feature has that feature in its own text without naming it. */
static const Feature **with_own(Arena *a, const Feature **fs, size_t *n, const Feature *own) {
    if (!own || features_have(fs, *n, own->name)) return fs;
    const Feature **out = arena_alloc(a, (*n + 1) * sizeof *out);
    if (*n) memcpy(out, fs, *n * sizeof *out);
    out[(*n)++] = own;
    return out;
}

/* The built-in features named by h's нужно entries and then by s (may be NULL), in that order;
   the files named are loaded on the way. */
static const Feature **resolve_needs(Loader *L, const Header *h, const Selection *s, size_t *nout, const char *by) {
    size_t nheader = 0, ncli = s ? s->nneeds : 0;
    for (size_t i = 0; i < h->nentries; i++)
        if (h->entries[i].word == HE_NEED) nheader += h->entries[i].nitems;
    Mention *m = arena_alloc(L->a, (nheader + ncli + 1) * sizeof *m);
    size_t n = 0;
    for (size_t i = 0; i < h->nentries; i++) {
        const HeaderEntry *e = &h->entries[i];
        if (e->word != HE_NEED) continue;
        for (size_t j = 0; j < e->nitems; j++) {
            const Id *id = &e->items[j].id;
            const Feature *f = need(L, id, by);
            for (size_t k = 0; k < n; k++)
                if (strcmp(m[k].id.name, id->name) == 0)
                    diag_fail(L->d, E_HEADER_DUP, id->loc, "feature '%s' is needed twice", id->name);
            m[n++] = (Mention){ f, *id };
        }
    }
    for (size_t i = 0; i < ncli; i++) {
        const Id *id = &s->needs[i];
        size_t k = 0;
        const char *near;
        find_feature(L->d, id, L->table, L->ntable, &near);          /* a version no row has, before a conflict or a file */
        while (k < n && strcmp(m[k].id.name, id->name) != 0) k++;
        if (k < n && id->has_version && m[k].id.has_version && m[k].id.version != id->version)
            diag_fail(L->d, E_FEATURE_CONFLICT, m[k].id.loc, "feature '%s' is needed at version %u and at version %u",
                      id->name, m[k].id.version, id->version);
        const Feature *f = need(L, id, by);
        if (k == n) { m[n++] = (Mention){ f, *id }; continue; }
        if (!id->has_version) continue;
        m[k].f = f; m[k].id.version = id->version; m[k].id.has_version = true;
    }

    const Feature **fs = arena_alloc(L->a, (n + 1) * sizeof *fs);
    *nout = 0;
    for (size_t i = 0; i < n; i++)
        if (m[i].f) fs[(*nout)++] = m[i].f;
    return fs;
}

Config config_resolve(Arena *a, Diag *d, const Header *h, const Selection *s,
                      const Feature *table, size_t ntable) {
    Config c = { .language = LANGUAGE, .language_version = LANGUAGE_VERSION };
    const Id *hmachine = NULL;
    for (size_t i = 0; i < h->nentries; i++) {
        const HeaderEntry *e = &h->entries[i];
        if (e->word == HE_LANGUAGE) check_language(d, &e->items[0].id);
        if (e->word == HE_MACHINE) hmachine = &e->items[0].id;
    }

    if (hmachine) c.machine = find_machine(d, hmachine);
    if (s->has_machine) {
        const Machine *named = find_machine(d, &s->machine);
        if (hmachine && named != c.machine)
            diag_fail(d, E_FEATURE_CONFLICT, hmachine->loc, "the header selects machine '%s', the command line '%s'",
                      c.machine->name, named->name);
        c.machine = named;
    }
    if (!c.machine) { c.machine = machine_find("ФЭСМ"); c.machine_default = true; }

    Loader L = { .a = a, .d = d, .libs = &s->libs, .machine = c.machine, .table = table, .ntable = ntable };
    FileKey main_key;
    if (d->files.len && file_key(d->files.data[0], &main_key)) VEC_PUSH(a, L.chain, main_key);
    c.features = resolve_needs(&L, h, s, &c.nfeatures, NULL);
    const Id *lib = entry_id(h, HE_LIBRARY);
    const char *near;
    if (lib) c.features = with_own(a, c.features, &c.nfeatures, find_feature(d, lib, table, ntable, &near));
    c.needed = L.needed.data;
    c.nneeded = L.needed.len;
    return c;
}

void library_entry_check(Arena *a, Diag *d, const Header *h, const char *path) {
    const char *slash = strrchr(path, '/'), *base = slash ? slash + 1 : path;
    size_t n = strlen(base), next = 0;
    bool eps = false;
    for (size_t x = 0; !eps && x < sizeof library_exts / sizeof *library_exts; x++) {
        next = strlen(library_exts[x]);
        eps = n > next && strcmp(base + n - next, library_exts[x]) == 0;
    }
    for (size_t i = 0; i < h->nentries; i++) {
        if (h->entries[i].word != HE_LIBRARY) continue;
        const Id *id = &h->entries[i].items[0].id;
        if (!eps || strlen(id->name) != n - next || memcmp(id->name, base, n - next) != 0)
            diag_fail(d, E_LIBRARY, id->loc, "entry 'библиотека' names '%s', but the file is '%s'; it belongs in '%s.eps' or '%s.эпс'",
                      id->name, diag_path(a, base), id->name, id->name);
    }
}

bool features_have(const Feature *const *fs, size_t n, const char *name) {
    for (size_t i = 0; i < n; i++)
        if (strcmp(fs[i]->name, name) == 0) return true;
    return false;
}

bool config_has(const Config *c, const char *name) { return features_have(c->features, c->nfeatures, name); }

bool config_file_has(const Config *c, uint32_t file, const char *name) {
    if (file == 0) return config_has(c, name);
    for (size_t k = 0; k < c->nneeded; k++)
        if (c->needed[k].file == file) return features_have(c->needed[k].features, c->needed[k].nfeatures, name);
    return false;
}

const char *feature_id(Arena *a, const Feature *f) {
    size_t len = strlen(f->name) + 12;
    char *id = arena_alloc(a, len);
    snprintf(id, len, "%s-%u", f->name, f->version);
    return id;
}
