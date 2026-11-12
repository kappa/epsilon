#include "feature.h"

#include <stdio.h>
#include <string.h>

const Feature feature_table[] = { { "строки", 1, FK_EXTENSION } };
const size_t feature_count = sizeof feature_table / sizeof feature_table[0];

static const char LANGUAGE[] = "Эпсилон";
enum { LANGUAGE_VERSION = 1972 };

static uint32_t fold(uint32_t c) {
    if (c >= 'A' && c <= 'Z') return c + ('a' - 'A');
    if (c >= 0x410 && c <= 0x42F) return c + 0x20;
    if (c == 0x401) return 0x451;
    return c;
}

/* Equal after folding A–Z, А–Я and Ё to lower case. */
static bool same_folded(const char *a, const char *b) {
    const char *ae = a + strlen(a), *be = b + strlen(b);
    while (a < ae && b < be) {
        uint32_t ca, cb;
        int na = utf8_decode(a, ae, &ca), nb = utf8_decode(b, be, &cb);
        if (na == 0 || nb == 0 || fold(ca) != fold(cb)) return false;
        a += na; b += nb;
    }
    return a == ae && b == be;
}

_Noreturn static void unknown(Diag *d, const char *what, const Id *id, const char *near) {
    diag_fail(d, E_FEATURE_UNKNOWN, id->loc, "unknown %s '%s'%s%s%s", what, id->name,
              near ? " — did you mean '" : "", near ? near : "", near ? "'?" : "");
}

_Noreturn static void no_version(Diag *d, const char *what, const Id *id) {
    diag_fail(d, E_FEATURE_UNKNOWN, id->loc, "%s '%s' is not available at version %u", what, id->name, id->version);
}

static void check_language(Diag *d, const Id *id) {
    if (strcmp(id->name, LANGUAGE) != 0) unknown(d, "language", id, same_folded(id->name, LANGUAGE) ? LANGUAGE : NULL);
    if (id->has_version && id->version != LANGUAGE_VERSION) no_version(d, "language", id);
}

static const Profile *find_machine(Diag *d, const Id *id) {
    const Profile *p = profile_find(id->name);
    if (!p) {
        const char *near = NULL;
        for (size_t i = 0; i < profile_count && !near; i++)
            if (same_folded(id->name, profile_table[i].name)) near = profile_table[i].name;
        unknown(d, "machine", id, near);
    }
    if (id->has_version && id->version != p->version) no_version(d, "machine", id);
    return p;
}

/* Without a version, the first row of that name. */
static const Feature *find_feature(Diag *d, const Id *id, const Feature *t, size_t n) {
    const char *near = NULL;
    bool named = false;
    for (size_t i = 0; i < n; i++) {
        if (strcmp(t[i].name, id->name) != 0) {
            if (!near && same_folded(id->name, t[i].name)) near = t[i].name;
            continue;
        }
        named = true;
        if (!id->has_version || t[i].version == id->version) return &t[i];
    }
    if (!named) unknown(d, "feature", id, near);
    no_version(d, "feature", id);
}

typedef struct { const Feature *f; Id id; } Mention;

Config config_resolve(Arena *a, Diag *d, const Header *h, const Selection *s,
                      const Feature *table, size_t ntable) {
    Config c = { .language = LANGUAGE, .language_version = LANGUAGE_VERSION };
    const Id *hmachine = NULL;
    size_t nheader = 0;
    for (size_t i = 0; i < h->nentries; i++) {
        const HeaderEntry *e = &h->entries[i];
        if (e->word == HE_LANGUAGE) check_language(d, &e->items[0].id);
        if (e->word == HE_MACHINE) hmachine = &e->items[0].id;
        if (e->word == HE_NEED) nheader += e->nitems;
    }

    if (hmachine) c.machine = find_machine(d, hmachine);
    if (s->has_machine) {
        const Profile *p = find_machine(d, &s->machine);
        if (hmachine && p != c.machine)
            diag_fail(d, E_FEATURE_CONFLICT, hmachine->loc, "the header selects machine '%s', the command line '%s'",
                      c.machine->name, p->name);
        c.machine = p;
    }
    if (!c.machine) { c.machine = profile_find("ФЭСМ"); c.machine_default = true; }

    Mention *m = arena_alloc(a, (nheader + s->nneeds + 1) * sizeof *m);
    size_t n = 0;
    for (size_t i = 0; i < h->nentries; i++) {
        const HeaderEntry *e = &h->entries[i];
        if (e->word != HE_NEED) continue;
        for (size_t j = 0; j < e->nitems; j++) {
            const Id *id = &e->items[j].id;
            const Feature *f = find_feature(d, id, table, ntable);
            for (size_t k = 0; k < n; k++)
                if (strcmp(m[k].id.name, id->name) == 0)
                    diag_fail(d, E_HEADER_DUP, id->loc, "feature '%s' is needed twice", id->name);
            m[n++] = (Mention){ f, *id };
        }
    }
    for (size_t i = 0; i < s->nneeds; i++) {
        const Id *id = &s->needs[i];
        const Feature *f = find_feature(d, id, table, ntable);
        size_t k = 0;
        while (k < n && strcmp(m[k].id.name, id->name) != 0) k++;
        if (k == n) { m[n++] = (Mention){ f, *id }; continue; }
        if (!id->has_version) continue;
        if (m[k].id.has_version && m[k].id.version != id->version)
            diag_fail(d, E_FEATURE_CONFLICT, m[k].id.loc, "feature '%s' is needed at version %u and at version %u",
                      id->name, m[k].id.version, id->version);
        m[k].f = f; m[k].id.version = id->version; m[k].id.has_version = true;
    }

    c.features = arena_alloc(a, (n + 1) * sizeof *c.features);
    for (size_t i = 0; i < n; i++) c.features[i] = m[i].f;
    c.nfeatures = n;
    return c;
}

bool config_has(const Config *c, const char *name) {
    for (size_t i = 0; i < c->nfeatures; i++)
        if (strcmp(c->features[i]->name, name) == 0) return true;
    return false;
}

const char *feature_id(Arena *a, const Feature *f) {
    size_t len = strlen(f->name) + 12;
    char *id = arena_alloc(a, len);
    snprintf(id, len, "%s-%u", f->name, f->version);
    return id;
}
