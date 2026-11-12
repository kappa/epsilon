# Needed Files and Katun Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** `нужно Катунь;` finds `Катунь.eps`, an ordinary EPSILON source file, and makes its procedures available; with it the example in `docs/katun.md` prints `сумма = 55`.

**Architecture:** A feature name that is not built in is looked for as a file in the library directories. The file is lexed and its header resolved like any program's; its statements are spliced in front of the program's own, files it needs first. Every token remembers its file, so diagnostics point into the right file, extensions apply per file, and names beginning `ь` are kept private to their file. Katun itself is EPSILON source in `lib/`, built on the printer command.

**Tech Stack:** C11, libc and POSIX (`<dirent.h>` in one file); `make`, `make test` (clang, ASan/UBSan), `make lint`.

**Spec:** `docs/program-header.md` sections "A header governs its own file", "Needing a file" and "Private names"; `docs/katun.md`; step 4 of `docs/superpowers/specs/2026-11-11-header-machine-katun-design.md`. Where the design and a contract disagree the contract wins.

**Depends on:** the plans `2026-11-11-program-header.md`, `2026-11-11-fesm-2-printer.md` and `2026-11-11-strings-extension.md`, complete and merged.

## As built by the header plan

Checked against the code after each of the three earlier plans; the last check ran the test programs below through the built translator with one file standing in for several, and prototyped Katun as a single file. **Where this section differs from a task's text below, this section is right.**

### Corrections after the strings plan

**All tasks**

- `config_has(const Config *, name)` exists. Add `bool features_have(const Feature *const *, size_t n, const char *name)` for a bare feature list, and express `config_has` through it.
- The string check is in `src/translate.c` just after the configuration is resolved; Task 5 makes it per file.
- `Program.strings` is in parse order, so the texts of needed files come first in `IrProgram.data`.
- `static_cells` and the call temporaries are fixed in a pass before lowering.

**Task 2**

- `libpath_build` skips a NULL default directory.
- `src/library.c` needs the same inline lint suppression for `_POSIX_C_SOURCE` that `src/main.c` has, with its reason.
- Add to `src/library.[ch]`: `char *library_read(Arena *, const char *path, size_t *n, const char **why);` returning the file's contents, or NULL with a reason (cannot open, read error, larger than the source limit). Only `src/main.c` can read a file today, through a static function; `translate` receives only the main source text, so the loader needs this.

**Task 4**

- Loading and splicing happen in the header stage: they are complete when `translate` returns at `STAGE_HEADER`, so `--print-config FILE` can list the needed files.
- The `libraries:` line of `--print-config` is printed from `Config.needed`. (`Config.features` holds built-in features only.)
- Splice order: concatenate the bodies of the needed files in their order (dependencies first, then as named), each followed by `;`, and insert that whole sequence once, immediately after the program's `начало`. Inserting them one at a time "immediately after `начало`" would reverse the order.
- Two more rows for the resolution table:

  | Condition | Error | At |
  |---|---|---|
  | The file is already loaded, and this mention gives a version the loaded file's `библиотека` entry does not have | `E_FEATURE_UNKNOWN` | the id |
  | The file found is the main file itself, or a file already in the chain under another path | `E_FEATURE_DEPENDENCY` | the id |

  Files are identified by device and inode (`stat`), not by path text, both for "already loaded" and for cycles; the main file is in the chain from the start.
- In `tests/test_cli.sh`, put `unset EPSILON_LIB` near the top, and set the variable for one command with `env EPSILON_LIB=… "$bin" …`, not with an assignment in front of the `expect` shell function, whose effect on later commands POSIX leaves unspecified.
- `Плохая.eps` will report its error at the needed file's `конец`, where the inserted `;` is located. That is accepted; the test asserts only the file and line.

**Task 5**

- **`--dump` and the test helper pick the wrong cell (Critical if left).** `IrSym` is `{name, addr}`; `find_sym` in `src/backend.c` and `sym_addr` in `tests/helpers.c` return the first match in address order, and a needed file's storage comes first. So `--dump ьн` and `t_run(…, "ьн", …)` would report the needed file's `ьн`. Give `IrSym` a field `bool hidden`, true for a private name of any file other than the main one, and make both lookups skip hidden symbols. Add `src/ir.h`, `src/backend.c`, `tests/helpers.c` and `docs/ir.md` to this task's files.
- `sema_check` has no way to know about `--strict-1972`. Add a `bool strict` parameter (it is called from `src/translate.c` and `tests/test_lower.c`).
- `tests/test_sema.c` has an existing assertion that `Ьx:=1` is `E_RESERVED_NAME` without strict mode. It becomes a strict-mode assertion; add the file to this task.
- **The marker must survive the machine's significant-prefix rule.** On `М220` only the first 5 characters of a name count, and `name_key` truncates; a marker appended to `ьдлина` would be cut off and two files' private names would merge. Make the file part of the key after truncation (or put the marker inside the significant prefix). Add a test: under machine `М220`, a program and a needed file that both use `ьсчётчик` keep separate values. (The needed test file must then make no claim about its machine.)

**Task 6**

- In Step 2 all six `E_DUP_NAME` lines fail before the change, not only the first three: today's messages cite a line and column with no file path, and the assertions require the path.

**Task 7**

- Fixed point, replacing "if `ьдлина + length > 256`": compare the length (or width) with 256 first, and only then add. A format near the top of the word, or a corrupt text length, would otherwise fail inside Katun with `R_ARITH_RANGE` instead of setting `СВ`.
- One more corpus program, `huge-format`: `нужно Катунь;` — `ЧИСЛО(0, 35184372088831, 1); a:=СВ; СТРОКА`, `run --dump a`, expecting an empty line and `a=1`.
- Each program body in the corpus table is followed by `; стоп конец*` (the bodies as written have no final separator).
- The message for an undeclared procedure says "no library catalog is selected", and `tests/corpus/core-1972/library-call-unresolved.expect` may pin that text. Reword the message to say that no selected feature or needed file provides the procedure, and adjust that `.expect` only if it matched on the old wording.
- A single-file prototype of Katun that produces every expected output of the corpus table exists at `.superpowers/sdd/2026-11-11-needed-files-katun/katun-prototype.txt` (not in the repository; ask the controller for it). It is a starting point, not the deliverable: it uses ordinary names where the library must use `ь` names.

**Task 8**

- `docs/fesm.md` has no row about the reserved prefix; add one describing private names.

- `lex` is also called directly in `tests/test_header.c` and `tests/test_lower.c`; `Diag.file` is set in two places in `src/main.c` and three in `tests/test_base.c`. Task 1 changes all of them.
- A printer failure makes the process exit with status 2 and print `epsilon: write error on standard output`, even when the program saw the failure and went on. Task 7's `katun-printer-fails` relies on this. A closed pipe no longer kills the process, so a Katun program piped into `head -c 1` behaves like the full-disk case.
- The single-file baselines that Task 6 changes were reproduced on the present code: `E_USE_BEFORE_DECL`, `P_LABEL_AS_DATA` and `E_DUP_NAME` at the first declaration.

- **Task 1.** `lex` is also called by `id_parse` in `src/header.c`, and `Diag.file` is also set in `src/main.c` (which uses the name `"command line"` for a selection built from flags), in `tests/helpers.c` and by hand in `tests/test_base.c`. All of them change with `Diag.files`.
- **Task 3.** In `header_parse` the "exactly one id" rule is written for `HE_LANGUAGE` and `HE_MACHINE` only, and duplicates are tracked by two booleans; `библиотека` needs a third case in each. The test macro `LC` below puts `setjmp` inside a conditional expression, which C11 §7.13.1.1 does not allow: write it as a small static function with an `if (setjmp(…))` statement instead, keeping the same six assertions.
- **Task 4.** `find_feature` in `src/feature.c` fails immediately on an unknown name (its `unknown()` helper does not return). It has to be restructured so that a name absent from the built-in table falls through to the file search, and only then fails. `Header.body == 0` means either "no `начало`" or "`начало` is the first token": to tell a needed file with no `начало`, look at its first token. `t_sel` in `tests/helpers.c` rebuilds a static `Selection` on each call, so `t_libs` must set state that `t_sel` merges in. `--print-config` rejects options by a deny-list, so `--library-path` already passes there, but the usage message lists the options and must name the new one.
- A file with tokens but no `начало` fails with `E_SYNTAX` in `translate` before the header is resolved; a needed file goes through the same check.
- A feature's printed id comes from `feature_id()` in `src/feature.[ch]`.

## Global Constraints

- C11 with libc and POSIX only; no other dependency; no generated code. Directory listing lives in `src/library.c` alone, which defines `_POSIX_C_SOURCE 200809L`.
- Error codes are API. Add `E_LIBRARY`; rename or reuse none.
- **There is no library kind.** Any `.eps` file can be needed, and any can be translated on its own. No C code knows the name `Катунь`.
- `нужно NAME` looks first in the built-in feature table, then for the file `NAME.eps` in: each `--library-path DIR` in order; each directory of the environment variable `EPSILON_LIB` (colon-separated, empty entries ignored); the default directory fixed at build time. The first match wins.
- A file matches only if a directory entry is byte-for-byte `NAME.eps`. Case is exact on every file system.
- The entry `библиотека NAME-N;` is optional. If present it has both a name and a version, and the name equals the file's base name without `.eps`.
- A header governs its own file: an extension applies only to the tokens of the file whose header names it.
- A name beginning `ь` or `Ь` is private to the file it is written in, in every file. Under `--strict-1972` such a name stays `E_RESERVED_NAME`.
- A needed file is included whole, once, before the file that needs it. A cycle is an error.
- Katun's public names are exactly `ТЕКСТ`, `ЧИСЛО`, `СТРОКА`, `РАЗМЕТКА`, `КАНАЛ`, `СВ`, `КЛ`. Everything else in it begins with `ь`. It does not select `строки` and contains no string.
- Every program in the existing corpus keeps its result.
- Each task ends with `make`, `make test` and `make lint` passing with no stray output, then one commit.
- Tests are minimal: one behaviour each. Comments only where the code cannot say it.

## Review Focus

1. **A program that reuses one of a needed file's public names** must get `E_DUP_NAME` at its own line, whatever the two kinds: declaring `СВ` as a word, a label `СВ:`, a label `ТЕКСТ:`. Today those three give `E_USE_BEFORE_DECL`, `P_LABEL_AS_DATA` inside the needed file, and `E_DUP_NAME` at the needed file's line. Tests in Task 6.
2. **Private names through an open procedure**: an open procedure described in a needed file and expanded in the program must touch the needed file's `ьн`, not the program's. Test in Task 5.
3. **A failure inside a needed file at run time** (a bad text address passed to `ТЕКСТ`) must be reported with the needed file's path and line, not the program's. Test in Task 7.
4. **`нужно катунь`** (wrong case) must be `E_FEATURE_UNKNOWN` with the hint, also on a file system that ignores case. Test in Task 2 (unit) and Task 7 (corpus).
5. **A diamond**: the program needs А and Б, both need В. В is included once and its initialisation runs once, before both. Test in Task 4.

---

### Task 1: Tokens remember their file

**Files:**
- Modify: `src/diag.h`, `src/diag.c`, `src/lexer.c`, `src/token.h`, `src/main.c`, `tests/helpers.c`, tests that build a `Diag` by hand
- Test: `tests/test_base.c`

**Interfaces:**
- Produces:

```c
typedef struct { uint32_t line, col, exp, file; } SrcLoc;     /* file: index into Diag.files; 0 = the file named on the command line */
/* in Diag, replacing `const char *file`: */
struct { const char **data; size_t len, cap; } files;        /* files.data[0] is the main file's name */
uint32_t diag_add_file(Diag *, Arena *, const char *path);   /* returns its index */
TokenVec lex(Arena *, Diag *, const char *src, size_t n, bool strict, uint32_t file);
```

- `diag_print` prints each record and each expansion note with the name of **that location's** file. A `loc.line == 0` failure still prints as `command line: …`.
- Existing positional initialisers such as `(SrcLoc){1, 1, 0}` stay valid; `file` is last and defaults to 0.

- [ ] **Step 1: Write the failing test** in `tests/test_base.c`:

```c
TEST(diag_files) {
    Arena *a = arena_new(); Diag d = {0}; char buf[256] = {0};
    CHECK(diag_add_file(&d, a, "prog.eps") == 0 && diag_add_file(&d, a, "lib/Б.eps") == 1);
    VEC_PUSH(a, d.exps, ((Expansion){ { 0, 0, 0, 0 }, NULL }));
    VEC_PUSH(a, d.exps, ((Expansion){ { 7, 3, 0, 0 }, "м" }));          /* called from prog.eps */
    diag_set(&d, E_KIND, (SrcLoc){ 4, 9, 1, 1 }, "bad");                 /* body token in lib/Б.eps */
    FILE *f = tmpfile(); if (!f) { T_FAIL("tmpfile failed"); return; }
    diag_print(&d, f); rewind(f); fread(buf, 1, sizeof buf - 1, f); fclose(f);
    CHECK_STR(buf, "lib/Б.eps:4:9: error[E_KIND]: bad\n"
                   "prog.eps:7:3: note: in expansion of open procedure 'м'\n");
    arena_free(a);
}
```

- [ ] **Step 2: Run** `make test T=base`. Expected: FAIL (does not build).

- [ ] **Step 3: Implement** and update every caller. All tokens are still lexed with file 0.

- [ ] **Step 4: Run** `make && make test && make lint`. Expected: all pass.

- [ ] **Step 5: Commit**

```bash
git add -A
git commit -m "refactor: source locations carry a file"
```

---

### Task 2: Find a file by name

**Files:**
- Create: `src/library.h`, `src/library.c`, `tests/test_library.c`, `tests/lib/a/Малая.eps`, `tests/lib/a/Общая.eps`, `tests/lib/b/Общая.eps`, `tests/lib/b/Другая.eps`
- Modify: `Makefile`

**Interfaces:**
- Produces, in `src/library.h`:

```c
typedef struct { const char **dirs; size_t ndirs; } LibPath;     /* in search order */
/* Appends, in this order: each flag dir, each non-empty entry of env (colon-separated, may be NULL), then dflt. */
LibPath libpath_build(Arena *, const char **flag_dirs, size_t nflags, const char *env, const char *dflt);
/* The path of the first directory entry named exactly NAME.eps, or NULL. On NULL, *hint is the
   base name (without .eps) of an entry that equals NAME after case folding, or NULL. */
const char *library_find(Arena *, const LibPath *, const char *name, const char **hint);
#ifndef EPSILON_LIBDIR
#define EPSILON_LIBDIR "lib"
#endif
```

- `library_find` lists each directory with `opendir`/`readdir` and compares names byte for byte; it never relies on `fopen` succeeding. A directory that cannot be opened is skipped. The case fold is the one `feature.c` uses for its hint; move it to `util` as `bool name_fold_equal(const char *, const char *);`.
- Makefile: both the normal and the sanitized build pass `-DEPSILON_LIBDIR='"$(abspath lib)"'`. `make lint` needs no change: the header has the fallback.
- The test files' contents do not matter in this task; give each a one-line valid program (`начало конец*`).

- [ ] **Step 1: Write the failing tests** in `tests/test_library.c` (tests run from the repository root):

```c
static const char *find(const char **dirs, size_t n, const char *name, const char **hint) {
    static Arena *a; if (!a) a = arena_new();
    LibPath p = libpath_build(a, dirs, n, NULL, NULL);
    return library_find(a, &p, name, hint);
}
TEST(search_order) {
    const char *ab[] = { "tests/lib/a", "tests/lib/b" }, *ba[] = { "tests/lib/b", "tests/lib/a" }, *h;
    CHECK_STR(find(ab, 2, "Общая", &h), "tests/lib/a/Общая.eps");
    CHECK_STR(find(ba, 2, "Общая", &h), "tests/lib/b/Общая.eps");
    CHECK_STR(find(ab, 2, "Другая", &h), "tests/lib/b/Другая.eps");
    CHECK(find(ab, 2, "Нет", &h) == NULL && h == NULL);
    CHECK(find(ab, 0, "Малая", &h) == NULL);
}
TEST(exact_case_and_hint) {
    const char *a[] = { "tests/lib/nowhere", "tests/lib/a" }, *h;
    CHECK(find(a, 2, "малая", &h) == NULL);
    CHECK_STR(h, "Малая");
    CHECK(find(a, 2, "Малая.eps", &h) == NULL);
}
TEST(path_building) {
    Arena *ar = arena_new(); const char *flags[] = { "x", "y" };
    LibPath p = libpath_build(ar, flags, 2, "e1::e2:", "d");
    CHECK(p.ndirs == 5);
    CHECK_STR(p.dirs[0], "x"); CHECK_STR(p.dirs[2], "e1"); CHECK_STR(p.dirs[3], "e2"); CHECK_STR(p.dirs[4], "d");
    CHECK(libpath_build(ar, NULL, 0, NULL, "d").ndirs == 1);
    arena_free(ar);
}
```

- [ ] **Step 2: Run** `make test T=library`. Expected: build fails.

- [ ] **Step 3: Implement.**

- [ ] **Step 4: Run** `make && make test && make lint`. Expected: all pass.

- [ ] **Step 5: Commit**

```bash
git add -A
git commit -m "feat: find a needed file in the library directories, exact case"
```

---

### Task 3: The `библиотека` entry

**Files:**
- Modify: `src/header.h`, `src/header.c`, `src/feature.h`, `src/feature.c`, `src/diag.h`
- Test: `tests/test_header.c`

**Interfaces:**
- Produces: `E_LIBRARY` in `ERR_CODES`, after `E_FEATURE_CONFLICT`. `HE_LIBRARY` in `HeaderWord`.
- `header_parse`: the word `библиотека` takes exactly one id, which must have a version (`E_HEADER_SYNTAX` at the id otherwise); other items are `E_HEADER_UNKNOWN`; a second `библиотека` is `E_HEADER_DUP`. It may stand anywhere `машина` may.
- Produces: `void library_entry_check(Diag *, const Header *, const char *path);` in `feature.h`. If the header has a `библиотека` entry whose name is not the base name of `path` without `.eps`, it fails with `E_LIBRARY` at the id. `Config` gains `const char *library_name; unsigned library_version; bool is_library;`.
- `translate` calls it for the main file with `Diag.files.data[0]`.

- [ ] **Step 1: Write the failing tests** in `tests/test_header.c`:

```c
TEST(library_entry) {
    CHECK(hp("библиотека Катунь-1; описание \"а\"; начало", false) == E_OK && H.entries[0].word == HE_LIBRARY);
    CHECK(hp("описание \"а\"; библиотека Катунь-1; начало", false) == E_OK);
    CHECK(hp("библиотека Катунь; начало", false) == E_HEADER_SYNTAX);
    CHECK(hp("библиотека \"Катунь\"; начало", false) == E_HEADER_UNKNOWN);
    CHECK(hp("библиотека А-1, Б-1; начало", false) == E_HEADER_UNKNOWN);
    CHECK(hp("библиотека А-1; библиотека А-1; начало", false) == E_HEADER_DUP);
    CHECK(hp("библиотека А-1; язык Эпсилон-1972; начало", false) == E_HEADER_ORDER);
}
TEST(library_name_matches_file) {
    #define LC(path, src) (hp(src, false), setjmp(D.jb) ? D.code : (library_entry_check(&D, &H, path), E_OK))
    CHECK(LC("lib/Катунь.eps", "библиотека Катунь-1; начало") == E_OK);
    CHECK(LC("Катунь.eps", "библиотека Катунь-1; начало") == E_OK);
    CHECK(LC("lib/Другая.eps", "библиотека Катунь-1; начало") == E_LIBRARY);
    CHECK(LC("lib/катунь.eps", "библиотека Катунь-1; начало") == E_LIBRARY);
    CHECK(LC("lib/Катунь.txt", "библиотека Катунь-1; начало") == E_LIBRARY);
    CHECK(LC("whatever.eps", "описание \"а\"; начало") == E_OK);
    #undef LC
}
```

- [ ] **Step 2: Run** `make test T=header`. Expected: FAIL.

- [ ] **Step 3: Implement.**

- [ ] **Step 4: Run** `make && make test && make lint`. Expected: all pass.

- [ ] **Step 5: Commit**

```bash
git add -A
git commit -m "feat: optional библиотека entry, checked against the file name"
```

---

### Task 4: Load needed files and splice them in

**Files:**
- Modify: `src/feature.h`, `src/feature.c`, `src/translate.h`, `src/translate.c`, `src/main.c`, `tests/helpers.h`, `tests/helpers.c`
- Create: files under `tests/lib/c/` (below), `tests/test_needed.c`

**Interfaces:**
- Consumes: `library_find`, `LibPath`, `library_entry_check`, `lex(…, file)`, `diag_add_file`.
- Produces: `Selection` gains `LibPath libs;`. `main.c` fills it from `--library-path DIR` (repeatable), `getenv("EPSILON_LIB")` and `EPSILON_LIBDIR`. Test helpers gain `void t_libs(const char **dirs, size_t n);` setting the path used by later `t_*` calls (default: none).
- Produces, in `Config`:

```c
typedef struct { const char *name; bool has_version; unsigned version;
                 const char *path; uint32_t file;                 /* index in Diag.files */
                 const char *needed_by;                           /* NULL if the program named it */
                 const Feature **features; size_t nfeatures; } Needed;   /* built-in features this file selected */
Needed *needed; size_t nneeded;                                   /* in splice order: dependencies first */
```

Resolution of one `нужно X` or `нужно X-N` (from a header or the command line), when `X` is not a built-in feature:

| Condition | Error | At |
|---|---|---|
| No file found | `E_FEATURE_UNKNOWN`; the message lists the directories searched and gives the hint if `library_find` returned one | the id |
| Found but unreadable, or longer than the source limit | `E_LIBRARY` | the id |
| `N` given and the file has no `библиотека` entry, or its version is not `N` | `E_FEATURE_UNKNOWN` | the id |
| The file's `библиотека` name is not `X` | `E_LIBRARY` | the entry, in the needed file |
| The file states a `машина` with another name, or an explicit version other than the program's | `E_FEATURE_CONFLICT` | the id |
| The file states a `язык` other than the program's | `E_FEATURE_CONFLICT` | the id |
| The file is already being loaded further up the chain (a cycle) | `E_FEATURE_DEPENDENCY` | the id |
| A file needed by a needed file cannot be found | `E_FEATURE_DEPENDENCY` | the `нужно` id in the file that asked |

A needed file's own header is parsed with `header_parse` and its `нужно` items resolved the same way: built-in features go into that file's `features`; other names are loaded recursively, before it. A file already loaded is not loaded again. Errors inside a needed file (lexical, header) are reported in it as usual.

Splice, in `translate.c`, for each `Needed` in order: take the tokens strictly between the file's first `начало` and its final `конец` `*`, followed by one `;` token (located at that `конец`), and insert them immediately after the program's `начало`. A needed file with no `начало`, or not ending in `конец*`, is `E_SYNTAX` in that file.

`--print-config` lists needed files on the `libraries:` line as `NAME-N (PATH)` or `NAME (PATH)`, adding `; needed by OTHER` inside the parentheses when a needed file asked for it.

Test files in `tests/lib/c/` (each sets a scalar so the order is observable):

| File | Content |
|---|---|
| `В.eps` | `библиотека В-3; начало вв:=1; порядок:=1 конец*` |
| `А.eps` | `нужно В; начало аа:=порядок+1; порядок:=аа; замкнутая процедура ДваА(ь1); начало результат:=ь1+ь1 конец конец*` |
| `Б.eps` | `библиотека Б-1; нужно В-3; начало бб:=порядок+1; порядок:=бб конец*` |
| `Цикл1.eps` | `нужно Цикл2; начало конец*` |
| `Цикл2.eps` | `нужно Цикл1; начало конец*` |
| `Стоп.eps` | `начало было:=1; стоп конец*` |
| `ДляМ220.eps` | `машина М220; начало конец*` |
| `Чужое.eps` | `библиотека Иное-1; начало конец*` |
| `Сирота.eps` | `нужно Нигде; начало конец*` |
| `Плохая.eps` | `начало x:= конец*` |

(`ь1` in `А.eps` is a formal. Until Task 5 the reserved-name check would reject it; in this task name the formal `формал` and rename it to `ь1` in Task 5.)

- [ ] **Step 1: Write the failing tests** in `tests/test_needed.c` (its `main` first calls `t_libs` with `{"tests/lib/c"}`):

```c
static uint64_t v[8];
TEST(procedures_and_order) {
    CHECK(t_run("нужно А, Б; начало ДваА(21); стоп конец*", "результат,вв,аа,бб", v) == E_OK);
    CHECK(v[0] == 42 && v[1] == 1 && v[2] == 2 && v[3] == 3);            /* В once, then А, then Б */
    CHECK(t_run("нужно Б, А; начало стоп конец*", "аа,бб", v) == E_OK && v[0] == 3 && v[1] == 2);
    CHECK(t_run("нужно Б-1, В-3; начало стоп конец*", "бб", v) == E_OK && v[0] == 2);
}
TEST(versions) {
    CHECK(t_err("нужно В-4; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN);
    CHECK(t_err("нужно А-1; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN);     /* А declares none */
    CHECK(t_err("нужно А; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK);
}
TEST(failures) {
    CHECK(t_err("нужно Нет; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN && strstr(t_msg(), "tests/lib/c"));
    CHECK(t_err("нужно а; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN && strstr(t_msg(), "did you mean 'А'"));
    CHECK(t_err("нужно Цикл1; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_DEPENDENCY);
    CHECK(t_err("нужно Сирота; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_DEPENDENCY && t_loc().file != 0);
    CHECK(t_err("нужно ДляМ220; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_CONFLICT && t_loc().file == 0);
    CHECK(t_err("нужно ДляМ220; начало стоп конец*", "М220", STAGE_SEMA) == E_OK);
    CHECK(t_err("нужно Чужое; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_LIBRARY && t_loc().file != 0);
    CHECK(t_err("нужно Плохая; начало стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX && t_loc().file != 0 && t_loc().line == 1);
}
TEST(stop_in_a_needed_file) {
    CHECK(t_run("нужно Стоп; начало после:=1; стоп конец*", "было,после", v) == E_OK);
    CHECK(v[0] == 1 && v[1] == UINT64_MAX);
}
TEST(error_in_program_keeps_its_line) {
    CHECK(t_err("нужно А;\nначало\n x:= ; стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_loc().file == 0 && t_loc().line == 3);
}
```

- [ ] **Step 2: Run** `make test T=needed`. Expected: FAIL.

- [ ] **Step 3: Implement.**

- [ ] **Step 4: Add CLI tests** in `tests/test_cli.sh` (`$need` is a temporary file `нужно Б; начало стоп конец*`):

| Name | Exit | Command | Also check |
|---|---|---|---|
| `library-path` | 0 | `run --library-path tests/lib/c --dump бб $need` | stdout is `бб=2` |
| `library-env` | 0 | `EPSILON_LIB=tests/lib/nowhere:tests/lib/c` `run --dump бб $need` | stdout is `бб=2` |
| `library-missing` | 1 | `check $need` | stderr has `E_FEATURE_UNKNOWN` |
| `need-flag` | 0 | `run --library-path tests/lib/c --need Б --dump бб $sum` | stdout is `бб=2` |
| `print-config-needed` | 0 | `--print-config --library-path tests/lib/c $need` | the `libraries:` line is `libraries: В-3 (tests/lib/c/В.eps; needed by Б), Б-1 (tests/lib/c/Б.eps)` |

- [ ] **Step 5: Run** `make && make test && make lint`. Expected: all pass.

- [ ] **Step 6: Commit**

```bash
git add -A
git commit -m "feat: нужно loads needed files and splices them before the program"
```

---

### Task 5: Per-file rules — strings and private names

**Files:**
- Modify: `src/translate.c`, `src/sema.c`, `src/diag.c`, `src/lower.c`, `src/backend.c`, `tests/lib/c/А.eps`
- Create: `tests/lib/c/Строчная.eps`, `tests/lib/c/Личная.eps`, `tests/lib/c/Макро.eps`
- Modify: `tests/corpus/core-1972/reserved-prefix.expect`
- Test: `tests/test_needed.c`

**Interfaces:**
- Consumes: `Needed.features`, `Needed.file`, `SrcLoc.file`.
- Applied to each file's tokens, before the splice:
  - **Strings.** A `T_STRING` token is allowed iff the features of *its* file include `строки` (the program's `Config.features` for file 0, the `Needed.features` otherwise). Otherwise `E_BAD_CHAR` at it.
  - **Private names.** A `T_NAME` or `T_PNAME` token beginning `ь`/`Ь` in a file other than file 0 has its text made distinct per file, so that no later stage can equate it with the same spelling from another file. File 0's tokens are left as written.
- **Names are shown as written.** Whatever marker is used, it must not appear in any diagnostic message, in `IrProgram.syms` names, in `--dump` output or in `epsilon tokens` output. `--dump ьн` refers to the main file's `ьн`.
- `check_name` in `sema.c` rejects an `ь` name with `E_RESERVED_NAME` only under `--strict-1972`.

Test files:

| File | Content |
|---|---|
| `Строчная.eps` | `нужно строки; начало ьт:="да"; замкнутая процедура ДлинаДа; начало список ьс[0×45]; ьс:=ьт; длина:=ьс[1] конец конец*` |
| `Личная.eps` | `начало ьн:=7; замкнутая процедура Личное; начало видно:=ьн конец; замкнутая процедура Пусто; начало видно:=ьпусто конец конец*` |
| `Макро.eps` | `начало ьн:=5; открытая процедура Плюс; начало ьн:=ьн+1 конец; замкнутая процедура Сколько; начало счёт:=ьн конец конец*` |

- [ ] **Step 1: Write the failing tests** in `tests/test_needed.c`:

```c
TEST(strings_per_file) {
    CHECK(t_run("нужно Строчная; начало ДлинаДа; стоп конец*", "длина", v) == E_OK && v[0] == 2);
    CHECK(t_err("нужно Строчная; начало x:=\"а\"; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_BAD_CHAR && t_loc().file == 0);
    CHECK(t_err("нужно А, строки; начало x:=\"а\"; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK);
}
TEST(private_names) {
    CHECK(t_run("нужно Личная; начало ьн:=1; Личное; мой:=ьн; стоп конец*", "видно,мой,ьн", v) == E_OK);
    CHECK(v[0] == 7 && v[1] == 1 && v[2] == 1);
    CHECK(t_run("нужно Личная, Макро; начало Плюс; Сколько; Личное; стоп конец*", "счёт,видно", v) == E_OK);
    CHECK(v[0] == 6 && v[1] == 7);                                   /* Макро's ьн went 5→6; Личная's stayed 7 */
    CHECK(t_run("нужно Макро; начало ьн:=100; Плюс; Сколько; стоп конец*", "счёт,ьн", v) == E_OK);
    CHECK(v[0] == 6 && v[1] == 100);
    CHECK(t_run("нужно А; начало ДваА(4); стоп конец*", "результат", v) == E_OK && v[0] == 8);
}
TEST(private_names_shown_as_written) {
    CHECK(t_run("нужно Личная; начало Пусто; стоп конец*", "", v) == R_UNINIT && t_loc().file != 0);
    CHECK(strstr(t_msg(), "'ьпусто'") != NULL);                      /* a needed file's private name, as written */
    for (const char *m = t_msg(); *m; m++) CHECK((unsigned char)*m >= 0x20);
    CHECK(t_err("нужно Личная; начало слово ьн[3]; ьн:=1; замкнутая процедура ьн; начало конец; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_DUP_NAME);
    CHECK(strstr(t_msg(), "'ьн'") != NULL);
}
TEST(strict_keeps_the_prohibition) {
    CHECK(t_err_strict("начало ьн:=1; стоп конец*", STAGE_SEMA) == E_RESERVED_NAME && t_loc().col == 8);
    CHECK(t_err("начало ьн:=1; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK);
}
```

(`t_err_strict(src, upto)` is a new helper in `tests/helpers`: `t_err` for machine ФЭСМ with `strict` true.)

- [ ] **Step 2: Run** `make test T=needed`. Expected: FAIL.

- [ ] **Step 3: Implement.** Rename the formal in `tests/lib/c/А.eps` to `ь1`. Add `--strict-1972` to the `args:` line of `tests/corpus/core-1972/reserved-prefix.expect`.

- [ ] **Step 4: Add a CLI test**: `run --library-path tests/lib/c --dump ьн` on `нужно Личная; начало ьн:=1; стоп конец*` prints `ьн=1`; `tokens --library-path tests/lib/c` on the same file prints only that file's tokens, with `ьн` as written.

- [ ] **Step 5: Run** `make && make test && make lint`. Expected: all pass.

- [ ] **Step 6: Commit**

```bash
git add -A
git commit -m "feat: extensions apply per file; names beginning ь are private to their file"
```

---

### Task 6: Name clashes between files

**Files:**
- Modify: `src/sema.c`
- Create: `tests/lib/c/Имена.eps`
- Test: `tests/test_needed.c`

**Interfaces:**
- Rule: when a global name is used incompatibly by two different files, the failure is `E_DUP_NAME`, located at the token in the file **loaded later** (a needed file is loaded before any file that needs it; the main file is last), and its message cites the other file's location (`PATH:LINE:COL`). Using another file's scalar as a scalar is not a clash.
- Within one file every existing error stays exactly as it is.

Test file `Имена.eps`: `начало Общий:=0; замкнутая процедура Действие; начало Общий:=Общий+1 конец; слово Запись[3:6] конец*`.

- [ ] **Step 1: Write the failing tests** in `tests/test_needed.c`:

```c
TEST(clashes_are_reported_in_the_needing_file) {
    #define CL(body) t_err("нужно Имена;\nначало\n" body "\nстоп конец*", "ФЭСМ", STAGE_SEMA)
    #define AT_PROGRAM (t_loc().file == 0 && t_loc().line == 3 && strstr(t_msg(), "Имена.eps"))
    CHECK(CL("слово Общий[3:6];") == E_DUP_NAME && AT_PROGRAM);                 /* was E_USE_BEFORE_DECL */
    CHECK(CL("Общий: x:=1;") == E_DUP_NAME && AT_PROGRAM);                      /* was P_LABEL_AS_DATA in Имена.eps */
    CHECK(CL("Действие: x:=1;") == E_DUP_NAME && AT_PROGRAM);                   /* was reported in Имена.eps */
    CHECK(CL("замкнутая процедура Действие; начало конец;") == E_DUP_NAME && AT_PROGRAM);
    CHECK(CL("список Запись[4×9];") == E_DUP_NAME && AT_PROGRAM);
    CHECK(CL("Запись: x:=1;") == E_DUP_NAME && AT_PROGRAM);
    CHECK(CL("Общий:=5; Действие; x:=Общий;") == E_OK);                         /* sharing a scalar is fine */
    #undef AT_PROGRAM
    #undef CL
}
TEST(single_file_errors_unchanged) {
    CHECK(t_err("начало x:=1; слово x[3]; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_USE_BEFORE_DECL);
    CHECK(t_err("начало М: x:=1; y:=М; стоп конец*", "ФЭСМ", STAGE_SEMA) == P_LABEL_AS_DATA);
}
```

- [ ] **Step 2: Run** `make test T=needed`. Expected: the first test FAILS on all six `E_DUP_NAME` lines.

- [ ] **Step 3: Implement** in `sema.c`: wherever a declaration, a label registration or a value use meets a symbol whose `loc.file` differs from the current token's file in a way that today yields `E_DUP_NAME`, `E_USE_BEFORE_DECL` or `P_LABEL_AS_DATA`, report `E_DUP_NAME` at whichever of the two locations belongs to the later-loaded file.

- [ ] **Step 4: Run** `make && make test && make lint`. Expected: all pass.

- [ ] **Step 5: Commit**

```bash
git add src/sema.c tests/lib/c/Имена.eps tests/test_needed.c
git commit -m "fix: report a name clash between files at the needing file's line"
```

---

### Task 7: Katun

**Files:**
- Create: `lib/Катунь.eps`, `tests/corpus/lib-katun/*.eps` with `.expect`
- Modify: `tests/test_cli.sh`

**Interfaces:**
- Consumes: the printer command `(1, x, 0, r)`; needed files; private names.
- Produces: `lib/Катунь.eps` implementing `docs/katun.md` exactly. Header:

```
библиотека Катунь-1;
описание "Катунь: печать текста и чисел";
машина ФЭСМ-2;
```

Fixed points (design, "Katun in EPSILON"):

- Initialisation, at the top level of the file: `список КЛ[256×45]`, the fill count `ьдлина := 0`, `СВ := 0`.
- `замкнутая процедура ТЕКСТ(ьт)`: reads the length through a zero-length full-word list whose header is assigned `ьт`; if `ьдлина + length > 256` sets `СВ := 1` and appends nothing; otherwise copies and sets `СВ := 0`.
- `замкнутая процедура ЧИСЛО(ьвид, ьформат, ьх)`: `СВ := 3` and nothing appended if `ьвид ≠ 0` or `ьх > 68719476735`. Otherwise counts the digits, takes the width as the larger of that and `ьформат`, applies the same fits-or-nothing rule (`СВ := 1`), then appends the padding spaces (code point 32) and the digits, most significant first. A digit is `48 + (q − (q/10)×10)`; `0` prints as one digit.
- `замкнутая процедура СТРОКА`: sends `КЛ[1…ьдлина]` with `(1, …, 0, ьр)`, then `(1, 10, 0, ьр)`; on the first `ьр ≠ 0` stops sending and sets `СВ := 2`, else `СВ := 0`; sets `ьдлина := 0` in every case.
- `замкнутая процедура РАЗМЕТКА(ь1, ь2, ь3, ь4, ь5, ь6)` and `замкнутая процедура КАНАЛ(ь1)`: `СВ := 4`, nothing else.
- No `стоп`, no string, no name outside the seven public ones that does not begin with `ь`.

- [ ] **Step 1: Write the corpus group** `lib-katun` first, each with `source: docs/katun.md`. `T(…)` below abbreviates building a stored text in a full-word list.

| File | Program (after the header shown) | `args:` | Expect |
|---|---|---|---|
| `sum` | header `нужно Катунь, строки;` — the example at the top of `docs/katun.md` | `run` | exit 0, `stdout: сумма = 55` |
| `numbers` | `нужно Катунь;` — `ЧИСЛО(0,0,0); СТРОКА; ЧИСЛО(0,0,68719476735); СТРОКА; ЧИСЛО(0,6,55); ЧИСЛО(0,1,123); СТРОКА` | `run` | `stdout: 0`, `stdout: 68719476735`, `stdout:     55123` |
| `stored-text` | `нужно Катунь;` — the `да!` example of `docs/katun.md` | `run` | `stdout: да!` |
| `empty-line` | `нужно Катунь;` — `СТРОКА; ЧИСЛО(0,0,1); СТРОКА` | `run` | `stdout: ` (empty), `stdout: 1` |
| `status-ok` | `нужно Катунь;` — `ЧИСЛО(0,0,1); a:=СВ; СТРОКА; b:=СВ` | `run --dump a,b` | `stdout: 1`, `stdout: a=0`, `stdout: b=0` |
| `line-full` | `нужно Катунь;` — a loop appending `ЧИСЛО(0,0,7)` 256 times, then `ЧИСЛО(0,0,8); a:=СВ; ЧИСЛО(0,2,8); b:=СВ; СТРОКА; c:=СВ` | `run --dump a,b,c` | one stdout line of 256 `7`s, then `a=1`, `b=1`, `c=0` |
| `bad-argument` | `нужно Катунь;` — `ЧИСЛО(1,0,5); a:=СВ; x:=68719476735; x:=x∨68719476736; ЧИСЛО(0,0,x); b:=СВ; СТРОКА` | `run --dump a,b` | `stdout: ` (empty), `a=3`, `b=3` |
| `undefined-procedures` | `нужно Катунь;` — `РАЗМЕТКА(1,2,3,4,5,6); a:=СВ; КАНАЛ(1); b:=СВ` | `run --dump a,b` | `a=4`, `b=4` |
| `own-private-names` | `нужно Катунь;` — `ьдлина:=5; ЧИСЛО(0,0,1); СТРОКА; x:=ьдлина` | `run --dump x` | `stdout: 1`, `x=5` |
| `string-needs-extension` | `нужно Катунь;` — `ТЕКСТ("а"); СТРОКА` | `check` | exit 1, `stderr: E_BAD_CHAR` |
| `clash-status` | `нужно Катунь;` — `слово СВ[3:6]` | `check` | exit 1, `stderr: E_DUP_NAME` |
| `clash-label` | `нужно Катунь;` — `ТЕКСТ: x:=1` | `check` | exit 1, `stderr: E_DUP_NAME` |
| `wrong-machine` | `машина М220; нужно Катунь;` | `check` | exit 1, `stderr: E_FEATURE_CONFLICT` |
| `wrong-case` | `нужно катунь;` | `check` | exit 1, `stderr: E_FEATURE_UNKNOWN`, `stderr: did you mean 'Катунь'` |
| `wrong-version` | `нужно Катунь-2;` | `check` | exit 1, `stderr: E_FEATURE_UNKNOWN` |
| `not-needed` | no header — `ЧИСЛО(0,0,1); СТРОКА` | `check` | exit 1, `stderr: E_UNDECLARED` |
| `huge-format` | `нужно Катунь;` — `ЧИСЛО(0, 35184372088831, 1); a:=СВ; СТРОКА` | `run --dump a` | `stdout: ` (empty), `a=1` |
| `bad-text-address` | `нужно Катунь;` — `ТЕКСТ(0); СТРОКА` | `run` | exit 2, `stderr: R_BAD_ADDRESS`, `stderr: Катунь.eps:` |

Each program is `начало BODY; стоп конец*`, with its header in front. For a `stdout:` line that must be empty, write `stdout: ` and confirm `tests/run_corpus.sh` accepts it; if it does not, extend the script minimally.

- [ ] **Step 2: Run** `make test`. Expected: the new group FAILS (`E_FEATURE_UNKNOWN`: no `Катунь.eps`).

- [ ] **Step 3: Write `lib/Катунь.eps`.**

- [ ] **Step 4: Add CLI tests** in `tests/test_cli.sh`:

| Name | Exit | Command | Also check |
|---|---|---|---|
| `katun-checks-alone` | 0 | `check lib/Катунь.eps` | |
| `katun-runs-alone` | 2 | `run lib/Катунь.eps` | stderr has `R_FELL_OFF_END` |
| `katun-config` | 0 | `--print-config tests/corpus/lib-katun/sum.eps` | `extensions: строки-1`; the `libraries:` line starts `libraries: Катунь-1 (` |
| `katun-printer-fails` | 2 | a program `нужно Катунь; начало ЧИСЛО(0,0,1); СТРОКА; СВ=2? да Д; стоп; Д: z:=0; y:=1/z конец*` run with `> /dev/full`; skipped if `/dev/full` is absent | stderr has `R_DIV_ZERO` |

- [ ] **Step 5: Run** `make && make test && make lint`. Expected: all pass.

- [ ] **Step 6: Commit**

```bash
git add -A
git commit -m "feat: the Катунь output library, written in EPSILON"
```

---

### Task 8: Documents

**Files:**
- Modify: `docs/program-header.md`, `docs/katun.md`, `docs/strings.md`, `docs/machines.md`, `docs/fesm.md`, `docs/ir.md`, `docs/EPSILON-Profiles-and-Extensions-v0.1.md`, `README.md`, `AGENTS.md`, `docs/README.md`

- [ ] **Step 1: Contracts.** `docs/program-header.md` and `docs/katun.md`: status becomes implemented; remove "proposed" and "not yet" wording that no longer holds; in `docs/katun.md` state where the file is (`lib/Катунь.eps`). `docs/program-header.md`: the open question about records is answered by `--print-config`; describe its `libraries:` line.

- [ ] **Step 2: `README.md`.** Replace the `--dump` example in "Try it" with the Katun program printing `сумма = 55`, keeping `--dump` as a second, shorter example. Document `--library-path`, `EPSILON_LIB` and the default library directory. Add "Writing a library": any `.eps` file can be needed; public names plain, private names with `ь`; the optional `библиотека` entry.

- [ ] **Step 3: `AGENTS.md`.** State (needed files, Katun, private names done; input still not started); Layout (`src/library.[ch]`, `lib/`, `tests/lib/`, `tests/test_library.c`, `tests/test_needed.c`, corpus groups `lib-katun`, `ext-strings`); "Things that will surprise you" (a library is just a needed file spliced before the program; `ь` names are per file; an extension applies to one file; a clash is reported at the needing file); Known gaps (file scope only for `ь`; a run-time extension could not be confined to a file); "Adding things" (a library: a file in `lib/` and a corpus group).

- [ ] **Step 4: The rest.** `docs/fesm.md`: the reserved-prefix row describes private names. `docs/ir.md`: `syms` shows private names as written. PE: §5.5 notes that Katun exists as a reconstruction (`docs/katun.md`); §8's order of work marks output as done through Katun and input as the remaining part of `aoc-io`; §9 register updated. `docs/README.md`: statuses; the three later plans and this one as records; `lib/Катунь.eps` under a new "Libraries" heading.

- [ ] **Step 5: Verify** every example pasted into a document by running it. Run `make && make test && make lint`.

- [ ] **Step 6: Commit**

```bash
git add -A
git commit -m "docs: needed files, private names and Katun as implemented"
```
