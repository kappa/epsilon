# Program Header and Names Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A source file can carry a header before `начало`; the translator resolves it with the command line into one configuration, rejects anything it does not understand, and knows its machines by their Russian names.

**Architecture:** The whole file is lexed as today. A new stage splits the tokens at the first `начало`, parses the header (`src/header.c`) and resolves it with the command-line selection (`src/feature.c`) into a `Config`; later stages receive the program tokens and `Config.machine`. No feature exists yet, so every `нужно` fails as unknown; the machinery is tested with a made-up table.

**Tech Stack:** C11, libc and POSIX; `make`, `make test` (clang, ASan/UBSan), `make lint`.

**Spec:** `docs/program-header.md` (the contract) and step 1 of `docs/superpowers/specs/2026-11-11-header-machine-katun-design.md` (the design). Where they disagree the contract wins. This plan covers step 1 only; steps 2–4 get their own plans.

## Global Constraints

- C11 with libc and POSIX only; no other dependency; no generated code.
- Error codes are API. Add the new ones; rename or reuse none.
- Translation stages fail through `diag_fail`; nothing in a header is ever skipped or guessed.
- Every program in the existing corpus keeps its result. A file with no header behaves as before.
- The old ids (`portable-45`, `m220`, `besm6`, `minsk22`, `@0.1`) and the options `--profile` and `--extension` stop working. No aliases.
- Names, exactly: language `Эпсилон` version `1972`; machines `ФЭСМ`, `М220`, `БЭСМ6`, `Минск22`, each at version `1`. The default machine is `ФЭСМ`.
- Entry words, exactly: `язык`, `машина`, `описание` (plural `описания`), `нужно`. The entry `библиотека` is not part of this plan.
- An id's hyphen is `-` (U+002D) only. Names are compared by exact bytes; case matters.
- Each task ends with `make`, `make test` and `make lint` passing with no stray output, then one commit.
- Tests are minimal: one behaviour each, asserting an error code, a location or a value. Comments only where the code cannot say it.

## Review Focus

1. **A header under `--strict-1972` that contains a hyphen** must be `E_HEADER_IN_STRICT`, not `E_ALIAS_IN_STRICT` from the lexer. Test in Task 3.
2. **Header words used as names after `начало`** (`язык:=1; нужно:=2`) must keep working: they are not reserved. Corpus program in Task 5.
3. **A file with no `начало` at all** must report the missing `начало` as today (`E_SYNTAX`), not a header error. Test in Task 5.
4. **A name that came from a flag** has no source position. Its error must print as `command line: error[…]: …`, not as `FILE:0:0`. Test in Task 6.
5. **An id with spaces around the hyphen** (`ФЭСМ - 1`), and an id that is only a number (`нужно 5;`), must be `E_HEADER_SYNTAX`. Tests in Task 3.

---

### Task 1: Lex double-quoted strings

A string token must exist before the header can use one. Until `строки` exists (step 3) it is rejected everywhere outside the header.

**Files:**
- Modify: `src/token.h`, `src/lexer.c`, `src/translate.c`
- Test: `tests/test_lexer.c`

**Interfaces:**
- Produces: `T_STRING` in `TokKind` (placed after `T_QUOTED`; `tok_names` entry `"STRING"`). `Token.text` holds the characters between the quotes.
- Produces: in `lex`, the ASCII-alias check of `--strict-1972` applies only from the first `T_BEGIN` token onward.

- [ ] **Step 1: Write the failing tests** in `tests/test_lexer.c`

```c
TEST(strings) {
    CHECK_STR(t_kinds("описание \"а б\"; начало", false), "NAME STRING SEMI BEGIN");
    CHECK(t_err("начало x:=\"а\nб\"", "portable-45", STAGE_LEX) == E_UNTERMINATED_QUOTE);
    CHECK(t_err("начало x:=\"а", "portable-45", STAGE_LEX) == E_UNTERMINATED_QUOTE);
    CHECK(t_err("начало x:=\"а\"; стоп конец*", "portable-45", STAGE_SEMA) == E_BAD_CHAR);
    CHECK(t_loc().line == 1 && t_loc().col == 11);
}
TEST(strict_alias_only_after_begin) {
    CHECK_STR(t_kinds("ФЭСМ-1 начало", true), "NAME MINUS NUMBER BEGIN");
    CHECK_STR(t_kinds("начало x:=y-1", true), "E_ALIAS_IN_STRICT");
}
```

- [ ] **Step 2: Run** `make test T=lexer`. Expected: both tests FAIL (`"` is `E_BAD_CHAR` at lex time; the hyphen is rejected).

- [ ] **Step 3: Implement.** In `lexer.c` add `lex_string` beside `lex_quoted` (same shape, delimiter `"`), dispatch on `cp == '"'`, and track whether a `T_BEGIN` has been pushed so `lex_operator` skips the alias rejection before it. In `translate.c`, after the `STAGE_LEX` return (so `tokens` still shows strings), fail with `E_BAD_CHAR` at the first `T_STRING` token (message: the character `"` is not an EPSILON symbol). Task 5 narrows this to the program text.

- [ ] **Step 4: Run** `make && make test && make lint`. Expected: all pass.

- [ ] **Step 5: Commit**

```bash
git add src/token.h src/lexer.c src/translate.c tests/test_lexer.c
git commit -m "feat: lex double-quoted strings, rejected outside a header"
```

---

### Task 2: Russian machine names and whole-number versions

**Files:**
- Modify: `src/profile.h`, `src/profile.c`, `src/main.c`, `tests/helpers.c`, every `tests/test_*.c` and `tests/corpus/*/*.expect` that names a machine, `tests/test_cli.sh`
- Test: `tests/test_base.c`

**Interfaces:**
- Produces:

```c
typedef struct {
    const char *name; unsigned version; const char *id;   /* "ФЭСМ", 1, "ФЭСМ-1" */
    /* …existing fields unchanged… */
} Profile;
const Profile *profile_find(const char *name);            /* exact bytes; NULL if unknown */
extern const Profile profile_table[]; extern const size_t profile_count;
```

- The table rows, in this order: `ФЭСМ`, `М220`, `БЭСМ6`, `Минск22`; every `version` is 1; other columns as today.
- `--profile` takes the new names in this task (`--profile М220`); it is replaced in Task 6. `--print-config` prints `profile: ФЭСМ-1 (default)`.

- [ ] **Step 1: Change the test** `profiles` in `tests/test_base.c` to the new names and add:

```c
    CHECK(profile_find("portable-45") == NULL && profile_find("фэсм") == NULL);
    CHECK_STR(profile_find("ФЭСМ")->id, "ФЭСМ-1");
    CHECK(profile_find("БЭСМ6")->version == 1 && profile_count == 4);
```

- [ ] **Step 2: Run** `make test T=base`. Expected: FAIL.

- [ ] **Step 3: Implement** the table and update every other use: `"portable-45"` → `"ФЭСМ"`, `"m220"` → `"М220"`, `"besm6"` → `"БЭСМ6"`, `"minsk22"` → `"Минск22"` in tests, helpers and `main.c`; corpus `args:` lines (`--profile М220`); the two `--print-config` expectations in `tests/test_cli.sh` (`profile: ФЭСМ-1 (default)`, `profile: М220-1`). Corpus directory names stay.

- [ ] **Step 4: Run** `make && make test && make lint`. Expected: all pass, 26 corpus programs.

- [ ] **Step 5: Commit**

```bash
git add -A
git commit -m "refactor: name the machines ФЭСМ, М220, БЭСМ6, Минск22 with whole-number versions"
```

---

### Task 3: Parse a header

A pure function from tokens to entries. Not yet called by `translate`.

**Files:**
- Create: `src/header.h`, `src/header.c`, `tests/test_header.c`
- Modify: `src/diag.h` (codes), `src/util.h`, `src/util.c` (`utf8_count`)

**Interfaces:**
- Produces, in `src/diag.h`, appended to `ERR_CODES` after `E_NESTING`: `E_HEADER_SYNTAX`, `E_HEADER_UNKNOWN`, `E_HEADER_DUP`, `E_HEADER_ORDER`, `E_HEADER_IN_STRICT`, `E_FEATURE_UNKNOWN`, `E_FEATURE_DEPENDENCY`, `E_FEATURE_CONFLICT`.
- Produces: `size_t utf8_count(const char *s, size_t len);` (code points in valid UTF-8).
- Produces, in `src/header.h`:

```c
typedef struct { const char *name; unsigned version; bool has_version; SrcLoc loc; } Id;
typedef struct { bool is_string; Id id; const char *text; SrcLoc loc; } HeaderItem;
typedef enum { HE_LANGUAGE, HE_MACHINE, HE_DESCRIPTION, HE_NEED } HeaderWord;
typedef struct { HeaderWord word; SrcLoc loc; HeaderItem *items; size_t nitems; } HeaderEntry;
typedef struct { HeaderEntry *entries; size_t nentries; size_t body; } Header;

/* all: the lexed file, ending with T_EOF. body is the index of the first
   T_BEGIN, or 0 with no entries if the file has none. Fails through diag_fail. */
Header header_parse(Arena *, Diag *, TokenVec all, bool strict);
/* "ФЭСМ-2" → name "ФЭСМ", version 2. false if text is not an id. loc is left zero. */
bool   id_parse(Arena *, const char *text, Id *out);
```

Rules `header_parse` implements (contract sections "Lexical rules", "Ids", "Grammar", "Entries"):

- A non-empty header under `strict` is `E_HEADER_IN_STRICT` at its first token, before anything else is checked.
- An entry is a `T_NAME` word, one or more items separated by `T_COMMA`, then `T_SEMI`. Anything else is `E_HEADER_SYNTAX` at the offending token (a missing `;` is reported at the token found instead).
- An id is `part { "-" part }`, `part` being `T_NAME` or `T_NUMBER`, the hyphen a `T_MINUS` whose text is `-`. Each token must start in the column where the previous one ends, on the same line (use `utf8_count`); otherwise `E_HEADER_SYNTAX`. If the last part is a number and there is more than one part, it is the version (decimal; above `UINT_MAX` is `E_HEADER_SYNTAX`) and the name is the text before its hyphen. An id that is a single number is `E_HEADER_SYNTAX`.
- Words: `язык` (exactly one id), `машина` (exactly one id), `описание`/`описания` (strings only, one or more), `нужно` (ids only, one or more). An unknown word, or items of the wrong kind or number, is `E_HEADER_UNKNOWN` at the word or the wrong item.
- `язык` or `машина` twice: `E_HEADER_DUP` at the second. `язык` present but not first: `E_HEADER_ORDER` at it.
- `id_parse` applies the same id rule to a byte string (for command-line ids): parts are maximal runs of letters and digits as the lexer defines them, joined by single `-`.

- [ ] **Step 1: Write the failing tests** in `tests/test_header.c` (new binary; `main` runs each). A local helper lexes with `lex()` and calls `header_parse` under `setjmp`, returning `d.code`:

```c
static Header H; static Diag D;
static ErrCode hp(const char *src, bool strict);   /* fills H and D */

TEST(entries) {
    CHECK(hp("язык Эпсилон-1972; машина ФЭСМ-2; описания \"а\", \"б\"; нужно Катунь-1, строки; начало стоп конец*", false) == E_OK);
    CHECK(H.nentries == 4 && H.entries[0].word == HE_LANGUAGE && H.entries[3].nitems == 2);
    CHECK_STR(H.entries[0].items[0].id.name, "Эпсилон");
    CHECK(H.entries[0].items[0].id.has_version && H.entries[0].items[0].id.version == 1972);
    CHECK_STR(H.entries[2].items[1].text, "б");
    CHECK(!H.entries[3].items[1].id.has_version);
    CHECK(H.body == 22);                       /* index of начало */
}
TEST(no_header) {
    CHECK(hp("начало стоп конец*", false) == E_OK && H.nentries == 0 && H.body == 0);
    CHECK(hp("стоп конец*", false) == E_OK && H.nentries == 0 && H.body == 0);      /* no начало */
    CHECK(hp("начало стоп конец*", true) == E_OK);
}
TEST(ids) {
    Id id; Arena *a = arena_new();
    CHECK(id_parse(a, "ФЭСМ-2", &id) && strcmp(id.name, "ФЭСМ") == 0 && id.version == 2);
    CHECK(id_parse(a, "а-б-3", &id) && strcmp(id.name, "а-б") == 0 && id.version == 3);
    CHECK(id_parse(a, "строки", &id) && !id.has_version);
    CHECK(!id_parse(a, "5", &id) && !id_parse(a, "", &id) && !id_parse(a, "а--1", &id) && !id_parse(a, "а-", &id));
    CHECK(!id_parse(a, "а б", &id) && !id_parse(a, "'а'", &id));
    arena_free(a);
}
TEST(errors) {
    CHECK(hp("нужно Катунь-1 начало", false) == E_HEADER_SYNTAX && D.loc.col == 16);
    CHECK(hp("нужно 'Катунь'; начало", false) == E_HEADER_SYNTAX);
    CHECK(hp("нужно Катунь - 1; начало", false) == E_HEADER_SYNTAX);
    CHECK(hp("нужно Катунь−1; начало", false) == E_HEADER_SYNTAX);      /* U+2212 is not a hyphen */
    CHECK(hp("нужно 5; начало", false) == E_HEADER_SYNTAX);
    CHECK(hp("нужно ; начало", false) == E_HEADER_SYNTAX);
    CHECK(hp("слово А; начало", false) == E_HEADER_SYNTAX);             /* a keyword is not an entry word */
    CHECK(hp("нужна Катунь; начало", false) == E_HEADER_UNKNOWN && D.loc.col == 1);
    CHECK(hp("описание решение; начало", false) == E_HEADER_UNKNOWN && D.loc.col == 10);
    CHECK(hp("нужно \"Катунь\"; начало", false) == E_HEADER_UNKNOWN);
    CHECK(hp("машина ФЭСМ, М220; начало", false) == E_HEADER_UNKNOWN);
    CHECK(hp("машина ФЭСМ; машина ФЭСМ; начало", false) == E_HEADER_DUP && D.loc.col == 14);
    CHECK(hp("машина ФЭСМ; язык Эпсилон-1972; начало", false) == E_HEADER_ORDER);
    CHECK(hp("машина ФЭСМ-1; начало", true) == E_HEADER_IN_STRICT && D.loc.col == 1);
}
```

- [ ] **Step 2: Run** `make test T=header`. Expected: build fails (no `header.h`).

- [ ] **Step 3: Implement** `utf8_count`, the codes, and `src/header.c`.

- [ ] **Step 4: Run** `make && make test && make lint`. Expected: all pass.

- [ ] **Step 5: Commit**

```bash
git add src/header.h src/header.c src/diag.h src/util.h src/util.c tests/test_header.c
git commit -m "feat: parse the program header"
```

---

### Task 4: Resolve a configuration

**Files:**
- Create: `src/feature.h`, `src/feature.c`
- Test: `tests/test_header.c`

**Interfaces:**
- Consumes: `Header`, `Id` (Task 3); `profile_find`, `profile_table` (Task 2).
- Produces, in `src/feature.h`:

```c
typedef enum { FK_EXTENSION, FK_SERVICE, FK_LIBRARY } FeatureKind;
typedef struct { const char *name; unsigned version; FeatureKind kind; } Feature;
extern const Feature feature_table[]; extern const size_t feature_count;   /* empty in this plan */

typedef struct { Id machine; bool has_machine; Id *needs; size_t nneeds; } Selection;   /* from the command line; locs are zero */
typedef struct {
    const char *language; unsigned language_version;      /* "Эпсилон", 1972 */
    const Profile *machine; bool machine_default;
    const Feature **features; size_t nfeatures;           /* in the order first named: header, then command line */
} Config;

Config config_resolve(Arena *, Diag *, const Header *, const Selection *,
                      const Feature *table, size_t ntable);
```

Rules (contract sections "Resolution" and "Command line"):

- Language: absent means `Эпсилон-1972`. A name other than `Эпсилон`, or a version other than 1972, is `E_FEATURE_UNKNOWN` at the id.
- Machine: from the header, the command line, both or neither (`ФЭСМ`, `machine_default` true). Unknown name, or a version the table row does not have: `E_FEATURE_UNKNOWN`. Header and command line naming different machines, or different explicit versions: `E_FEATURE_CONFLICT` at the header id. A mention without a version agrees with any version.
- Features: every `нужно` item, then every command-line need. The same name twice in the header: `E_HEADER_DUP` at the second. Unknown name or version: `E_FEATURE_UNKNOWN`. Named in both header and command line with different explicit versions: `E_FEATURE_CONFLICT` at the header id; otherwise it is one feature.
- **Location.** An error about a header id is at that id's `loc`. An error about a command-line id is at `(SrcLoc){0}` (line 0 means "command line"; Task 6 prints it).
- **The hint.** When an unknown language, machine or feature name equals a known one after folding case, the message ends ` — did you mean 'X'?` with the known spelling. Fold `A–Z`, `А–Я` (U+0410–U+042F) and `Ё` (U+0401) to lower case; nothing else. The fold is used only here.

- [ ] **Step 1: Write the failing tests** in `tests/test_header.c`. A helper `rs(header_src, machine_flag, need_flag)` lexes, parses the header, builds a `Selection` with `id_parse` from the two optional flag strings, and calls `config_resolve` with this table:

```c
static const Feature T[] = { { "строки", 1, FK_EXTENSION }, { "Катунь", 2, FK_LIBRARY } };
static Config C;
static ErrCode rs(const char *src, const char *machine, const char *need);

TEST(defaults) {
    CHECK(rs("начало", NULL, NULL) == E_OK);
    CHECK_STR(C.machine->id, "ФЭСМ-1");
    CHECK(C.machine_default && C.nfeatures == 0 && C.language_version == 1972);
}
TEST(selection) {
    CHECK(rs("машина М220; нужно Катунь-2, строки; начало", NULL, NULL) == E_OK);
    CHECK_STR(C.machine->name, "М220");
    CHECK(!C.machine_default && C.nfeatures == 2 && C.features[0]->kind == FK_LIBRARY);
    CHECK(rs("нужно строки; начало", "М220", "Катунь") == E_OK && C.nfeatures == 2 && !C.machine_default);
    CHECK(rs("машина М220; нужно строки-1; начало", "М220-1", "строки") == E_OK && C.nfeatures == 1);
}
TEST(unknown) {
    CHECK(rs("язык Алгол-60; начало", NULL, NULL) == E_FEATURE_UNKNOWN);
    CHECK(rs("язык Эпсилон-1973; начало", NULL, NULL) == E_FEATURE_UNKNOWN);
    CHECK(rs("машина ФЭСМ-9; начало", NULL, NULL) == E_FEATURE_UNKNOWN && D.loc.col == 8);
    CHECK(rs("нужно Катунь-1; начало", NULL, NULL) == E_FEATURE_UNKNOWN);
    CHECK(rs("начало", "pdp11", NULL) == E_FEATURE_UNKNOWN && D.loc.line == 0);
    CHECK(rs("начало", NULL, "Котунь") == E_FEATURE_UNKNOWN && D.loc.line == 0);
}
TEST(hint) {
    CHECK(rs("машина фэсм; начало", NULL, NULL) == E_FEATURE_UNKNOWN && strstr(D.msg, "did you mean 'ФЭСМ'"));
    CHECK(rs("нужно катунь; начало", NULL, NULL) == E_FEATURE_UNKNOWN && strstr(D.msg, "did you mean 'Катунь'"));
    CHECK(rs("язык эпсилон; начало", NULL, NULL) == E_FEATURE_UNKNOWN && strstr(D.msg, "did you mean 'Эпсилон'"));
    CHECK(rs("нужно Котунь; начало", NULL, NULL) == E_FEATURE_UNKNOWN && !strstr(D.msg, "did you mean"));
}
TEST(conflicts) {
    CHECK(rs("нужно строки, строки-1; начало", NULL, NULL) == E_HEADER_DUP && D.loc.col == 15);
    CHECK(rs("машина ФЭСМ; начало", "М220", NULL) == E_FEATURE_CONFLICT && D.loc.line == 1 && D.loc.col == 8);
    CHECK(rs("нужно Катунь-2; начало", NULL, "Катунь-3") == E_FEATURE_UNKNOWN);          /* 3 does not exist */
    CHECK(rs("начало", NULL, NULL) == E_OK && feature_count == 0);
}
```

- [ ] **Step 2: Run** `make test T=header`. Expected: build fails (no `feature.h`).

- [ ] **Step 3: Implement** `src/feature.c`.

- [ ] **Step 4: Run** `make && make test && make lint`. Expected: all pass.

- [ ] **Step 5: Commit**

```bash
git add src/feature.h src/feature.c tests/test_header.c
git commit -m "feat: resolve header and command-line selection into a configuration"
```

---

### Task 5: Translate through the header

**Files:**
- Modify: `src/translate.h`, `src/translate.c`, `src/ir.h`, `src/lower.c`, `src/main.c`, `tests/helpers.h`, `tests/helpers.c`, tests that call `translate` directly
- Create: `tests/corpus/header/*.eps` with `.expect`, `tests/corpus/negative-feature-tests/string-without-extension.{eps,expect}`
- Test: `tests/test_header.c`

**Interfaces:**
- Consumes: `header_parse`, `config_resolve`, `Selection`, `Config`.
- Produces:

```c
typedef enum { STAGE_LEX, STAGE_HEADER, STAGE_EXPAND, STAGE_PARSE, STAGE_SEMA, STAGE_LOWER } Stage;
typedef struct { TokenVec tokens; Header header; Config config; Expanded expanded;
                 Program *ast; Sema *sema; IrProgram *ir; } Translation;
bool translate(Arena *, Diag *, const Selection *, const char *src, size_t n,
               bool strict, Stage upto, Translation *out);
```

- `tokens` is the whole file. Stages after `STAGE_HEADER` receive `config.machine` and the token vector that starts at `header.body` (a slice of `tokens`; it still ends with `T_EOF`).
- The `T_STRING` rejection of Task 1 now applies only to tokens at index `header.body` and beyond, and runs after the configuration is resolved.
- `IrProgram` gains `const char **features; size_t nfeatures;` (ids as `name-version`), filled by `lower` from the `Config`; `profile_id` is the machine's `id`. `lower` takes the `Config` where it took the `Profile`.
- `tests/helpers`: `t_err(src, machine, upto)` keeps its signature (the name is passed as a command-line machine); add `const Selection *t_sel(const char *machine);` for tests that call `translate` directly.
- `main.c` builds a `Selection` from `--profile` (still that spelling until Task 6) and passes it.

- [ ] **Step 1: Write the failing tests** in `tests/test_header.c`:

```c
TEST(through_translate) {
    uint64_t v[2];
    CHECK(t_run("описание \"а\"; начало язык:=1; нужно:=2; стоп конец*", "язык,нужно", v) == E_OK && v[0] == 1 && v[1] == 2);
    CHECK(t_err("машина М220; начало список A[4×9]; x:=A[K+1]; стоп конец*", "М220", STAGE_SEMA) == P_INDEX_FORM);
    CHECK(t_err("машина М220; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_CONFLICT);
    CHECK(t_err("стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX);                    /* no начало: not a header error */
    CHECK(t_err("описание \"x\"; начало x:=\"а\"; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_BAD_CHAR && t_loc().col == 25);
    CHECK(t_err("нужно строки; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN);
    CHECK(t_err("машина ФЭСМ; начало стоп конец*", "ФЭСМ", STAGE_LEX) == E_OK);
}
TEST(error_location_counts_header_lines) {
    CHECK(t_err("описание \"а\";\nначало\n  $ конец*", "ФЭСМ", STAGE_LEX) == E_BAD_CHAR && t_loc().line == 3);
    CHECK(t_err("описание \"а\";\nначало\n x:=; стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX && t_loc().line == 3);
}
```

- [ ] **Step 2: Run** `make test T=header`. Expected: FAIL.

- [ ] **Step 3: Implement** the stage in `translate.c`, the `IrProgram` fields, and update callers.

- [ ] **Step 4: Add the corpus programs.** Group `header`, each with `source: docs/program-header.md`:

| File | Source | `args:` | Expect |
|---|---|---|---|
| `short` | `описание "сумма"; начало s:=55; стоп конец*` | `run --dump s` | exit 0, `stdout: s=55` |
| `full` | `язык Эпсилон-1972; машина ФЭСМ-1; описания "а", "б"; начало s:=1; стоп конец*` | `run --dump s` | exit 0, `stdout: s=1` |
| `words-not-reserved` | `начало язык:=1; машина:=2; описание:=3; нужно:=4; стоп конец*` | `run --dump нужно` | exit 0, `stdout: нужно=4` |
| `machine-from-header` | `машина М220; начало список A[4×9]; x:=A[K+1]; стоп конец*` | `check` | exit 1, `stderr: P_INDEX_FORM` |
| `missing-semicolon` | `машина ФЭСМ начало стоп конец*` | `check` | exit 1, `stderr: E_HEADER_SYNTAX` |
| `single-quotes` | `нужно 'Катунь'; начало стоп конец*` | `check` | exit 1, `stderr: E_HEADER_SYNTAX` |
| `spaced-id` | `машина ФЭСМ - 1; начало стоп конец*` | `check` | exit 1, `stderr: E_HEADER_SYNTAX` |
| `unknown-word` | `нужна Катунь; начало стоп конец*` | `check` | exit 1, `stderr: E_HEADER_UNKNOWN` |
| `not-a-string` | `описание решение; начало стоп конец*` | `check` | exit 1, `stderr: E_HEADER_UNKNOWN` |
| `duplicate-machine` | `машина ФЭСМ; машина ФЭСМ; начало стоп конец*` | `check` | exit 1, `stderr: E_HEADER_DUP` |
| `language-not-first` | `машина ФЭСМ; язык Эпсилон-1972; начало стоп конец*` | `check` | exit 1, `stderr: E_HEADER_ORDER` |
| `unknown-feature` | `нужно Котунь; начало стоп конец*` | `check` | exit 1, `stderr: E_FEATURE_UNKNOWN` |
| `unknown-version` | `машина ФЭСМ-9; начало стоп конец*` | `check` | exit 1, `stderr: E_FEATURE_UNKNOWN` |
| `wrong-case` | `машина фэсм; начало стоп конец*` | `check` | exit 1, `stderr: E_FEATURE_UNKNOWN`, `stderr: did you mean 'ФЭСМ'` |
| `strict` | `описание "а"; начало стоп конец*` | `check --strict-1972` | exit 1, `stderr: E_HEADER_IN_STRICT` |

And `negative-feature-tests/string-without-extension`: `начало x:="а"; стоп конец*`, `check`, exit 1, `stderr: E_BAD_CHAR`, `source: docs/strings.md`.

- [ ] **Step 5: Run** `make && make test && make lint`. Expected: all pass; corpus reports 42 passed.

- [ ] **Step 6: Commit**

```bash
git add -A
git commit -m "feat: resolve the program header before translating the program"
```

---

### Task 6: Command line

**Files:**
- Modify: `src/main.c`, `src/diag.c`, `tests/test_cli.sh`, `tests/test_base.c`, corpus `.expect` files using `--profile`, `tests/corpus/negative-feature-tests/unknown-extension.{eps,expect}`
- Create: `tests/corpus/header/flag-conflict.{eps,expect}`

**Interfaces:**
- Consumes: `translate` with `Selection`, `id_parse`, `Config`.
- Produces: `diag_print` prints a failure whose `loc.line == 0` as `command line: CLASS[CODE]: MESSAGE` (no file, line or column, no expansion notes).

Behaviour (design, "Command line"):

- `--machine ID` replaces `--profile`; `--need ID` (repeatable) replaces `--extension`. The two old options are unknown options (exit 64).
- Usage errors (exit 64): an unknown option, a missing value, an `ID` for which `id_parse` fails, `--need` together with `--strict-1972`.
- Every configuration error is a translation error (exit 1) printed by `diag_print`, including an unknown `--machine` or `--need` name.
- `--print-config [FILE]`: translate up to `STAGE_HEADER` (an empty source when there is no FILE) and print:

  ```
  language: Эпсилон-1972
  machine: ФЭСМ-1 (default)
  extensions: (none)
  services: (none)
  libraries: (none)
  backend: vm
  ```

  `(default)` only when `Config.machine_default`. Each kind line lists that kind's features as `name-version`, comma-and-space separated, or `(none)`. `backend:` is `(none)` for a machine that cannot run. It accepts `--machine`, `--need`, `--backend` and `--strict-1972` only.
- `epsilon tokens FILE` prints header tokens too; a `STRING` token is shown with its double quotes. `tokens --expanded` prints the program tokens only.

- [ ] **Step 1: Write the failing tests.** In `tests/test_base.c`:

```c
TEST(diag_command_line) {
    Diag d = {0}; d.file = "t.eps"; char buf[128] = {0};
    diag_set(&d, E_FEATURE_UNKNOWN, (SrcLoc){0}, "unknown machine 'pdp11'");
    FILE *f = tmpfile(); if (!f) { T_FAIL("tmpfile failed"); return; }
    diag_print(&d, f); rewind(f); fread(buf, 1, sizeof buf - 1, f); fclose(f);
    CHECK_STR(buf, "command line: error[E_FEATURE_UNKNOWN]: unknown machine 'pdp11'\n");
}
```

In `tests/test_cli.sh`, replacing the `--profile`, `--extension` and `--print-config` cases (use the script's existing `expect`, `stdout_is` and stderr helpers; `$sum` is the sum55 program, `$hdr` a new temporary file holding `машина М220; описание "а"; начало стоп конец*`):

| Name | Exit | Command | Also check |
|---|---|---|---|
| `old-profile-option` | 64 | `check --profile ФЭСМ $sum` | |
| `old-extension-option` | 64 | `check --extension x $sum` | |
| `bad-id` | 64 | `check --machine 'ФЭСМ - 1' $sum` | |
| `need-with-strict` | 64 | `check --strict-1972 --need строки $sum` | |
| `unknown-machine` | 1 | `check --machine pdp11 $sum` | stderr has `command line: error[E_FEATURE_UNKNOWN]` |
| `unknown-need` | 1 | `check --need Котунь $sum` | stderr has `command line: error[E_FEATURE_UNKNOWN]` |
| `machine-flag` | 1 | `run --machine М220 $sum` | stderr has `P_NO_BACKEND` |
| `print-config` | 0 | `--print-config` | stdout is the six lines above |
| `print-config-machine` | 0 | `--print-config --machine М220` | `machine: М220-1`, `backend: (none)` |
| `print-config-file` | 0 | `--print-config $hdr` | `machine: М220-1` (no `(default)`) |
| `print-config-bad-file` | 1 | `--print-config` on a file with `нужна x; начало` | stderr has `E_HEADER_UNKNOWN` |
| `tokens-header` | 0 | `tokens $hdr` | stdout's second line is `1:8 NAME М220`; a line `1:23 STRING "а"` |

- [ ] **Step 2: Run** `make test`. Expected: the new cases FAIL.

- [ ] **Step 3: Implement** in `main.c` and `diag.c`. Update the corpus: `--profile М220` → `--machine М220` in `profile-m220/*.expect`; rewrite `negative-feature-tests/unknown-extension` to `args: check --need signed-integers`, `exit: 1`, `stderr: E_FEATURE_UNKNOWN`; add `header/flag-conflict` (`машина ФЭСМ; начало стоп конец*`, `args: check --machine М220`, exit 1, `stderr: E_FEATURE_CONFLICT`).

- [ ] **Step 4: Run** `make && make test && make lint`. Expected: all pass; corpus reports 43 passed.

- [ ] **Step 5: Commit**

```bash
git add -A
git commit -m "feat: --machine, --need and --print-config FILE"
```

---

### Task 7: Documents

**Files:**
- Rename: `docs/portable-45.md` → `docs/fesm.md`
- Modify: `docs/fesm.md`, `README.md`, `AGENTS.md`, `docs/README.md`, `docs/program-header.md`, `docs/machines.md`, `docs/ir.md`

- [ ] **Step 1: `docs/fesm.md`.** Retitle to the ФЭСМ-1 machine; replace `portable-45@0.1` and the other old ids with the new names throughout; replace the `--print-config` sample with the new six lines; in the historical-machines table use `М220-1`, `БЭСМ6-1`, `Минск22-1`. State once that ФЭСМ was called `portable-45` before.

- [ ] **Step 2: `README.md`.** Synopsis and options: `--machine NAME (default ФЭСМ)`, `--need ID`, `--print-config [FILE]`; remove `--profile` and `--extension`. Add a short "Header" section with the example from the top of `docs/program-header.md` reduced to what works now (`описание`, `машина`), and say that no feature can be needed yet. Fix the document link to `docs/fesm.md`.

- [ ] **Step 3: `AGENTS.md`.** Commands (`check --machine М220 FILE`); State (header implemented; machines renamed); Layout (`src/header.[ch]`, `src/feature.[ch]`, `tests/test_header.c`, corpus group `header`); "Adding things": a machine is a row in `src/profile.c`, a built-in feature a row in `feature_table`; replace `docs/portable-45.md` with `docs/fesm.md` everywhere.

- [ ] **Step 4: Status notes.** `docs/program-header.md`: status line becomes "implemented except `библиотека`, needing a file and private `ь` names (step 4); no feature exists yet". `docs/machines.md`: the "Machines today" table and the renaming paragraph reflect that the names are now in the translator. `docs/ir.md`: any `portable-45` mention becomes ФЭСМ. `docs/README.md`: update the rows for the renamed and re-statused documents and add this plan as a record.

- [ ] **Step 5: Verify** `grep -rn "portable-45\|--profile\|--extension\|m220\|besm6\|minsk22" README.md AGENTS.md docs/*.md src tests` returns only the deliberate "formerly called" mentions and the corpus directory names `profile-portable-45` and `profile-m220`. Run `make && make test && make lint`.

- [ ] **Step 6: Commit**

```bash
git add -A
git commit -m "docs: describe the header and the renamed machines as implemented"
```
