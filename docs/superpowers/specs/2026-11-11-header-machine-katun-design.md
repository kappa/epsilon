# Program header, ФЭСМ-2, strings, and Katun: implementation design

**Date:** 2026-11-11
**Status:** approved and built: steps 1–3 (the program header, ФЭСМ-2, the `строки` extension) and step 4 (needed files and Katun). Kept as a record; the contracts in `docs/` describe what the code does.

## Intent

The corpus of EPSILON programs cannot grow much while the only way to observe
a program is `--dump`. Programs need to print. Alex wants printing to arrive
the way the 1972 system did it: as a library written in EPSILON (Katun), kept
in a source file anyone can read and change, running on a machine that has a
printer command, and selected by the program itself in a short header.

That takes four pieces, each specified in its own document. This design says
how the translator implements them.

| Step | Delivers | Contract |
|---|---|---|
| 1 | The program header, feature selection, and the Russian names | `docs/program-header.md` |
| 2 | Machine `ФЭСМ-2` with one printer command | `docs/machines.md` |
| 3 | The `строки` extension: double-quoted strings | `docs/strings.md` |
| 4 | Needing a file, private `ь` names, and the library `Катунь-1` | `docs/program-header.md`, `docs/katun.md` |

The contracts are binding. Where this design and a contract disagree, the
contract wins and this design is wrong.

## Goals

- After step 1, a program can carry a header; the translator resolves and
  reports the configuration and rejects anything it does not understand.
  Machines carry their Russian names.
- After step 2, any `ФЭСМ` program can print a character with `(1, x, 0, r)`.
- After step 3, a program that selects `строки` can write `"…"` and get the
  address of a stored text.
- After step 4, the example at the top of `docs/katun.md` prints
  `сумма = 55`, with Katun read from `lib/Катунь.eps`.
- Each step leaves `make`, `make test` and `make lint` passing, and is
  planned, built and merged on its own.

## Non-goals

- Input of any kind.
- `РАЗМЕТКА` and `КАНАЛ` beyond their reserved behaviour.
- A second machine with a backend; per-machine memory representation
  (open question in `docs/machines.md`).
- A second backend. The interfaces are shaped so one can be added, no more.
- Escapes inside strings; any operation on strings.
- Keeping earlier versions of a machine or the old ids (`portable-45@0.1`)
  working. There is no backward compatibility at this stage.

## Anti-goals

- **Silently accepting what is not understood.** No header entry, name,
  version or machine command may be skipped or guessed.
- **Changing the meaning of an existing program.** Every program in the
  current corpus keeps its result. A file with no header behaves as today.
- **A file's language decided anywhere but in its own header.** An extension
  never reaches a file from another file.
- **A special kind of file.** There is no library kind and no privileged
  code. Katun is an ordinary EPSILON file and may use nothing a user program
  could not write itself.
- **Library source hidden in the translator.** A library is a file on disk,
  read at translation time. Nothing of Katun is compiled into the executable,
  and no C code knows Katun's name.
- **Katun logic in C.** Line buffering, text copying and number formatting are
  EPSILON. The only C added for output is the printer command.

## Constraints

- C11 with libc and POSIX, no other dependency and no generated code. Alex
  widened the rule from "libc only": the translator need not build on
  non-POSIX systems. `AGENTS.md` is updated to say so.
- Error codes are API: new ones are added, none renamed.
- The IR remains the only thing a backend sees.
- Alex's decisions, recorded in the contracts, are not reopened here: header
  before `начало`; must-understand; `язык`, `машина`, `описание`, `нужно`;
  every entry optional; bare Russian names with exact case and a
  "did you mean" hint; `-number` versions, names never ending in a number;
  double-quoted strings, single quotes for codes only; flags never override
  the source; one feature namespace; a header governs its own file; a
  library is just a file another file needs; names beginning `ь` are private
  to their file; any program may use machine commands; the four-field command form; opaque
  command sets check nothing; each backend implements one machine; no earlier
  machine versions kept; the line-oriented printer; Katun in EPSILON, in its
  own file, with `СВ` values 0–4.

---

## Step 1: the program header and the names

### Flow

```
lex whole file → split at first начало → parse header → resolve configuration
                                       ↘ program tokens → expand → parse → …
```

The lexer does not depend on the machine, so the whole file is lexed before
the machine is known.

### Lexer

- A new token kind, `T_STRING`, for `"…"`: any characters up to the closing
  double quote on the same line. Unterminated is `E_UNTERMINATED_QUOTE`.
  The lexer produces it everywhere; whether it is allowed is decided later.
- After the configuration is resolved, a `T_STRING` token in the program text
  is `E_BAD_CHAR` at its opening quote. (Step 3 makes this conditional on
  `строки`.)
- A double quote was always an error, and stays one, but two details change:
  an unclosed `"` is now `E_UNTERMINATED_QUOTE`, and because strings are
  rejected after the whole file is lexed, a later lexical error in the same
  file is reported in preference to an earlier complete string. No valid
  program is affected.
- The hyphen of an id is the `-` character, which the lexer already yields as
  a minus token whose text is `-`. The Unicode minus `−` is not a hyphen.
- Under `--strict-1972` a non-empty header must be reported as
  `E_HEADER_IN_STRICT`, not as `E_ALIAS_IN_STRICT` for a hyphen it contains.

### `src/header.[ch]`

Parses the tokens before the first `начало` into entries. It knows the
grammar of `docs/program-header.md` and the entry words; it does not know
which names exist.

```c
typedef struct { const char *name; unsigned version; bool has_version; SrcLoc loc; } Id;
typedef struct { bool is_string; Id id; const char *text; SrcLoc loc; } HeaderItem;
typedef struct { const char *word; SrcLoc loc; HeaderItem *items; size_t nitems; } HeaderEntry;
typedef struct { HeaderEntry *entries; size_t nentries; size_t body; } Header;   /* body: index of the first начало */

Header header_parse(Arena *, Diag *, TokenVec all, bool strict);
bool   id_parse(Arena *, const char *text, Id *out);          /* for command-line ids */
```

- An id is `part { "-" part }` with no whitespace between tokens; a trailing
  number part is the version; the name is the remaining text, hyphens
  included. A name whose last part is a number cannot be written, by
  construction.
- It reports `E_HEADER_SYNTAX`, `E_HEADER_UNKNOWN`, `E_HEADER_DUP` (`язык` or
  `машина` repeated), `E_HEADER_ORDER`, `E_HEADER_IN_STRICT`.
- A file with no `начало` has no header: all its tokens go to the parser,
  which reports the missing `начало` as today.

### `src/feature.[ch]`

Holds the table of built-in features and resolves a configuration.

```c
typedef enum { FK_EXTENSION, FK_SERVICE, FK_LIBRARY } FeatureKind;
typedef struct { const char *name; unsigned version; FeatureKind kind; } Feature;   /* built into the translator */

typedef struct { Id id; bool from_cli; } Want;
typedef struct {
    const char *language; unsigned language_version;
    const Profile *machine; bool machine_default, has_backend;
    const Feature **features; size_t nfeatures;      /* in the order first named */
    /* step 4 adds the loaded libraries */
} Config;

Config config_resolve(Arena *, Diag *, const Header *, const Want *cli_machine,
                      const Want *cli_needs, size_t ncli,
                      const Feature *table, size_t ntable);
```

- The table is a parameter so the rules can be unit-tested with a made-up
  table. The real table is empty after step 1, so `нужно` with any name is
  `E_FEATURE_UNKNOWN` until step 3.
- It reports `E_HEADER_DUP` (a feature named twice), `E_FEATURE_UNKNOWN`,
  `E_FEATURE_CONFLICT`. `E_FEATURE_DEPENDENCY` is added to the code list now
  and first used in step 4.
- **The hint.** When an unknown name equals a known language, machine or
  built-in feature name apart from case, the message ends "did you mean
  'X'?". Case is folded for basic Latin and for Cyrillic А–я and Ё only; this
  is used for the hint and nowhere else. Step 4 extends the hint to needed
  files.

### Names and versions

The translator provides exactly one version of each machine and of the
language.

| Was | Becomes |
|---|---|
| specification `epsilon-1972-draft-0.1` | language `Эпсилон`, version 1972 |
| `portable-45@0.1` | `ФЭСМ-1` |
| `m220@0.1`, `besm6@0.1`, `minsk22@0.1` | `М220-1`, `БЭСМ6-1`, `Минск22-1` |

`Profile` holds the name and a numeric version. `profile_find(name, version,
has_version)` returns the row for `name` when no version is asked for or the
version matches.

The old names stop working. Tests, the corpus `.expect` files, `README.md`,
`AGENTS.md` and `docs/portable-45.md` are updated; the latter is renamed
`docs/fesm.md`. Corpus directory names are unchanged.

### `translate()`

```c
typedef struct { Want machine; bool has_machine; Want *needs; size_t nneeds; } Selection;   /* from the command line */
bool translate(Arena *, Diag *, const Selection *, const char *src, size_t n,
               bool strict, Stage upto, Translation *out);
```

`Translation` gains `Header header; Config config;`. A new stage
`STAGE_HEADER` sits between `STAGE_LEX` and `STAGE_EXPAND`. Later stages
receive `config.machine` where they received the profile, and the token
vector starting at `header.body`.

`IrProgram` records the machine id (as today) and the ids of the features in
effect.

### Command line

- `--machine ID` replaces `--profile`. `--need ID`, repeatable, replaces
  `--extension`. Both old options become unknown options. Ids are written as
  in a header (`--need Катунь-1`).
- `--print-config` accepts an optional FILE and reports that file's resolved
  configuration:

  ```
  language: Эпсилон-1972
  machine: ФЭСМ-1 (default)
  extensions: (none)
  services: (none)
  libraries: (none)
  backend: vm
  ```

  Features are listed under their kind, comma-separated, with versions.
- A malformed command line is a usage error (exit 64): an unknown option, a
  missing value, an id that is not written as an id, or `--need` together
  with `--strict-1972`.
- Every problem with the configuration itself is a translation error
  (exit 1), wherever the name came from: an unknown machine or feature, an
  unknown version, a conflict, a disagreement between a flag and the header.
  It is located at the header token concerned; a name that came from a flag
  is reported as `command line: error[…]`, with no line or column. This
  holds for `--print-config` with or without a FILE.
- Ids from the command line are resolved inside `translate()`, together with
  the header, not in `main.c`.
- `epsilon tokens FILE` prints header tokens too. `--expanded` prints the
  program tokens only.

### Tests

`tests/test_header.c` for `header_parse`, `id_parse` and `config_resolve`; a
corpus group `header` with the valid and invalid examples of
`docs/program-header.md`, one per error code; CLI tests for `--machine`,
`--need`, `--print-config FILE` and flag/header disagreement. The corpus
program `negative-feature-tests/unknown-extension` is rewritten to use
`--need`.

---

## Step 2: `ФЭСМ-2`

### Machine table

`Profile` loses `machine_commands` and `executable` and gains a command set:

```c
typedef enum { CS_NONE, CS_OPAQUE, CS_DEFINED } CommandSetKind;
typedef struct { unsigned op; bool a1, a2, a3; } Command;        /* which fields the command uses */
typedef struct { CommandSetKind kind; const Command *cmds; size_t ncmds; } CommandSet;
```

| Machine | Command set |
|---|---|
| `ФЭСМ-2` | defined: `{ op 1, a1 used, a2 unused, a3 used }` |
| `М220-1`, `БЭСМ6-1`, `Минск22-1` | opaque |

`ФЭСМ-2` replaces `ФЭСМ-1`; `машина ФЭСМ-1` becomes an unknown version.

### Backends

```c
typedef struct { const char *name;
                 const char *machine; unsigned machine_version;   /* the one machine it implements */
                 int (*run)(const IrProgram *, const RunOpts *, FILE *out, Diag *); } Backend;
const Backend *backend_find(const Profile *machine, const char *name);   /* name NULL = the machine's default */
```

The VM backend names `ФЭСМ`, version 2. The backend is chosen after the
configuration is resolved, because the machine may come from the header:

- `Args.backend` is NULL unless `--backend` was given.
- `translate.c`, which drives the stages and is not one of them, asks the
  registry whether the resolved machine has a backend and records it in
  `Config.has_backend`. `lower` fails with `P_NO_BACKEND` when it is false;
  `lower` itself does not see the registry.
- `--backend NAME` that is unknown, or that does not implement the resolved
  machine, is a usage error (exit 64), reported after the header is read.
- `check` and `tokens` never need a backend.

### Parsing and checking a command

For an opaque set nothing changes: the tokens are kept raw.

For a defined set the parser reads `( op , f , f , f )`:

- `op` is a number token whose digits are all octal; its value is read in
  base 8. Otherwise `E_SYNTAX`.
- Each field is a primary, parsed as an actual parameter of a call is.
- Exactly three fields, else `E_SYNTAX`.

`Stmt` (`ST_MACHINE`) carries `op` in `value` and the fields in `args`
(`nargs == 3`) when the set is defined, and `raw` when it is opaque.

Sema, for a defined set:

- `op` not in the set: `P_MACHINE_COMMAND`.
- An unused field must be the number `0`, else `P_MACHINE_COMMAND`.
- A used `a1`/`a2` may be anything that can stand as an operand on the right
  of an assignment, and is checked the same way, with the same error codes.
- A used `a3` may be anything that can stand on the left of an assignment,
  and is checked the same way.
- Names are created in textual order, `a1`, `a2`, `a3`.
- A label on a command is a jump target only (`P_LABEL_AS_DATA` if used as
  data).

### IR

One new instruction, `I_CMD`: `aux` holds the operation code, `a` and `b` the
inputs, `dst` the output. An unused input is the immediate 0; an unused output
is `OPD_NONE`, printed `_`.

```
0007 cmd 1 @5 #0 -> @6
```

The IR gives `cmd` no meaning; `docs/ir.md` says so and points to the
machine's document.

### VM

`cmd` with operation 1:

1. Read `a` (ordinary operand read, with its failures).
2. If the value is not a Unicode scalar value (above 0x10FFFF, or
   0xD800–0xDFFF): fail with the new code `R_BAD_CHARACTER`.
3. Write the UTF-8 encoding to the run's output stream.
4. If the character is a line break (code point 10), flush the stream.
5. Store into `dst`: 1 if the stream's error flag is set, else 0.

This is the line-oriented printer of `docs/machines.md`. The error flag is
never cleared, which makes a failure permanent. The stream's own buffering is
left alone, so a line longer than its buffer may be transmitted early; the
contract allows that. Output still buffered when the run ends is flushed by
`main` as today.

Any other operation in a `cmd` is malformed IR. A `cmd` is one step.

The VM gains an output stream (`FILE *` in `VmOpts`, set by the backend from
its `out` argument). `--dump` output goes to the same stream after `стоп`.

If standard output is in an error state when the process ends, the exit code
is 2 as today, even if the program saw the non-zero result and carried on.

### Documents

- `docs/fesm.md`: version 2, a "Machine commands" section, and the backend
  contract moved in from `docs/ir.md`.
- `docs/ir.md`: `cmd`; loses "What a backend must provide" to the machine
  document, keeping a pointer.
- `docs/machines.md`, `AGENTS.md`, `README.md` updated to the implemented
  state.

### Tests

Unit tests in `test_parser.c`, `test_sema.c`, `test_lower.c`, `test_vm.c`;
corpus programs that print characters, including a non-ASCII one, an invalid
code point, a non-zero unused field, an unknown operation, and
`машина ФЭСМ-1` rejected as an unknown version. The existing
`machine-command.eps` (`(50,2500,0,0)`) still fails with `P_MACHINE_COMMAND`.
A CLI test with `/dev/full`, where it exists, that the line break's `r` is 1.

---

## Step 3: the `строки` extension

The feature table gains `{ "строки", 1, FK_EXTENSION }`. It is accepted on
every machine, check-only ones included; built-in features carry no machine
requirement in this design.

### Tokens

A `T_STRING` token in the program text is allowed when the token's file has
selected `строки`, and is `E_BAD_CHAR` otherwise. After this step there is
still only one file; step 4 makes the test per file.

### Parser and sema

A string is a new kind of primary, `PR_STRING`, carrying the token's raw
text. The parser accepts it wherever it accepts a number as a primary. Places
that do not take a primary (a destination, a subscript, a declaration, a
shift count) reject it with their existing errors.

Sema decodes each string from UTF-8 into code points and appends it to a
table of texts. **Each `PR_STRING` in the parsed program is its own text**;
identical strings are not merged. Strings copied by open-procedure expansion
are separate tokens by then, so each copy is separate.

### Stored data in the IR

`IrProgram` gains a block of pre-filled cells:

```c
uint64_t *data; size_t ndata;     /* cells static_cells+1 … static_cells+ndata, defined at start */
```

Each text occupies `1 + length` consecutive cells of it: the length, then one
code point per cell (`docs/strings.md`). Lowering knows each text's address
and emits the string as an immediate operand holding it.

Memory becomes: named storage, call temporaries, **data**, heap. The VM
writes the data cells before the first instruction and marks them fully
defined. They are ordinary cells afterwards and may be written.

`ir_print` is unchanged (it prints instructions only). `docs/ir.md` describes
the data block next to layouts and code sets; `docs/fesm.md` adds it to the
memory row.

### Tests

Unit tests for the lexer, parser, sema, lowering (the data block and the
immediate) and VM. Corpus group `ext-strings`: a string read back through a
zero-length full-word list (`список S[0×45]; S := "да"; n := S[1]; c := S[2]`
dumps 2 and 1076); an empty string; two identical strings at different
addresses; a string without `строки` (`E_BAD_CHAR`); a string as a
destination and in a subscript (errors); single-quoted code names unaffected
with the extension on.

---

## Step 4: needing a file, and Katun

### Finding a needed file

A feature name that is not in the built-in table is looked for as a file:
the file `NAME.eps` in each `--library-path DIR` in order, then in each
directory of the environment variable `EPSILON_LIB` (colon-separated, empty
entries ignored), then in the default library directory. The first file found
is used.

- The default directory is fixed at build time: the Makefile passes
  `-DEPSILON_LIBDIR="…"` with the absolute path of the repository's `lib/`.
- Not found: `E_FEATURE_UNKNOWN`; the message lists the directories searched.
- Found but unreadable, or over the source size limit: the new code
  `E_LIBRARY`. Errors inside the file are reported in it like any others.
- **Case is exact on every file system.** The search lists each directory
  (`opendir`/`readdir`) and accepts only an entry whose name is byte-for-byte
  `NAME.eps`; it does not rely on `fopen` succeeding, which would accept the
  wrong case on a case-insensitive file system.
- **The hint.** If no directory has `NAME.eps` but one has a file whose name
  differs only by case, the `E_FEATURE_UNKNOWN` message ends "did you mean
  'X'?", using the same case folding as for built-in names.
- Directory listing is confined to one source file, which defines
  `_POSIX_C_SOURCE 200809L` and includes `<dirent.h>`.

### The needed file's header

`header_parse` learns the entry `библиотека` in this step: exactly one id,
which must carry a version (`E_HEADER_SYNTAX` otherwise). It is optional and
accepted in any file.

Whenever a file has the entry, its name must equal the file's base name
without `.eps`, else `E_LIBRARY`. This holds for the file named on the
command line too.

In the file found for `нужно X` or `нужно X-N`:

| Condition | Error |
|---|---|
| `N` was given and the file has no `библиотека` entry, or its version is not `N` | `E_FEATURE_UNKNOWN` |
| Its `машина` is stated and names another machine or version than the program's | `E_FEATURE_CONFLICT` |
| Its `язык` is stated and is not the program's | `E_FEATURE_CONFLICT` |

A needed file's `нужно` may name:

- **built-in extensions**, which then apply to that file's own tokens only;
- **other files**, which are loaded the same way and placed before the file
  that needs them. A file is loaded once however many ask for it. A cycle is
  `E_FEATURE_DEPENDENCY`, as is a needed file that cannot be found.

There is no library kind. Any file can be needed, and the file named on the
command line is treated like any other program whether or not it was written
to be needed.

`Config` records each loaded file: name, version if declared, path, and which file
asked for it, if any. `--print-config` lists them as libraries:

```
libraries: Катунь-1 (/…/lib/Катунь.eps)
```

### Joining needed files to the program

For each loaded file, dependencies first, then in the order named:

1. Lex the file and parse its header.
2. Apply the per-file token rules below.
3. Take the tokens strictly between its `начало` and its final `конец *`.
4. Insert them, followed by `;`, immediately after the program's `начало`.

Expansion, parsing, sema and lowering then see one program. A needed file's
statements therefore run before the user's first statement. All of the file
is included. A `стоп` in it is not an error; the program stops there.

### Name clashes between files

A clash between a global name of a needed file and a name in a file that
needs it must be reported as `E_DUP_NAME` at the token in the **needing**
file, citing the needed file's location, whatever the two kinds are. Using a
needed file's scalar as a scalar is not a clash; it is the same scalar.

Sema does not do this today. With the needed file first in the token stream,
a program that declares `СВ` gets `E_USE_BEFORE_DECL`; a label `СВ:` makes
Katun's own `СВ := 0` fail with `P_LABEL_AS_DATA` inside `Катунь.eps`; a label
`ТЕКСТ:` gives `E_DUP_NAME` but at Katun's line. The builder changes sema's
order or its duplicate check so that all three become `E_DUP_NAME` at the
program's line.

### Files in locations

`SrcLoc` gains a fourth field, `file` (0 = the file named on the command
line; *n* = entry *n* of a file table in `Diag`). `Diag.file` becomes that
table. Diagnostics and expansion notes print the path of the token's own
file.

### Per-file token rules

Applied to each file's tokens, once, before expansion:

- **Strings.** `T_STRING` is allowed only if that file's header selected
  `строки`; otherwise `E_BAD_CHAR`.
- **Private names.** A name token beginning `ь`/`Ь` is private to its file.
  The translator makes the name distinct per file before any stage compares
  names (for instance by qualifying its key with the file index), in every
  file including the main one. Diagnostics, `--dump` and the IR symbol table
  show the name as written; `--dump ьн` refers to the main file's `ьн`.
- Because the rule is applied to tokens, an open procedure's body keeps the
  private names of the file it was written in wherever it is expanded.

`check_name` in `sema.c` no longer rejects `ь` names, except under
`--strict-1972`, where it reports `E_RESERVED_NAME` as today. Strict mode
never meets a needed file: it rejects any header, and `--need` with
`--strict-1972` is a usage error. The corpus
program `core-1972/reserved-prefix` gains `--strict-1972` in its `args:`.

### Katun in EPSILON

`lib/Катунь.eps` implements `docs/katun.md`. Its header:

```
библиотека Катунь-1;
описание "Катунь: печать текста и чисел";
машина ФЭСМ-2;
```

Fixed points:

- It does not select `строки` and contains no string.
- The line is `КЛ`, a list of 256 full-word elements, declared in the
  initialisation, with its fill count in an `ь` scalar.
- `ТЕКСТ` and `ЧИСЛО` check that the whole addition fits before appending
  anything.
- A stored text is read through a zero-length full-word list whose header is
  assigned the text's address.
- `ЧИСЛО` produces digits by repeated division by 10, after rejecting `вид`
  other than 0 and `x` above 2³⁶−1.
- `СТРОКА` sends each character with `(1, c, 0, r)`, then code point 10. On
  the first non-zero `r`, which normally comes from the line break, it stops
  sending and sets `СВ` to 2. It empties the line in every case.
- `РАЗМЕТКА` (six formals) and `КАНАЛ` (one formal) only set `СВ` to 4.
- Every formal and every internal name begins `ь`. The public names are
  exactly `ТЕКСТ`, `ЧИСЛО`, `СТРОКА`, `РАЗМЕТКА`, `КАНАЛ`, `СВ`, `КЛ`.

### Tests

Unit tests for the search order (flag, `EPSILON_LIB`, default), the header
checks, the splice and its ordering, a cycle, file-aware locations and the
per-file rules, using small files under `tests/`. Among them: a program and a
needed file that both use `ьн` and do not interfere; an open procedure from a
needed file that uses its own `ьн` when expanded in the program; a needed
file with no `библиотека` entry, needed with and without a version; one whose
version does not match; one whose `библиотека` name is not its file name; a
`библиотека` entry without a version; a needed file containing `стоп`.

Corpus group `lib-katun`: the example of `docs/katun.md`; padding; Cyrillic
text; a stored text built in a list, with `нужно Катунь;` and no `строки`;
`ТЕКСТ("…")` without `строки` (`E_BAD_CHAR`); an empty line; a full line
(`СВ` = 1 and nothing appended); `вид` ≠ 0 and an oversized `x` (`СВ` = 3);
`РАЗМЕТКА` and `КАНАЛ` (`СВ` = 4); a program declaring `СВ`, a program with a label `СВ:`, and a program with a label
`ТЕКСТ:` (each `E_DUP_NAME` at the program's line);
a program with its own `ь` names alongside Katun's; `нужно Катунь` with
`машина М220` (`E_FEATURE_CONFLICT`); `нужно катунь` (`E_FEATURE_UNKNOWN`
with the hint);
a call to `ТЕКСТ` without `нужно Катунь` (the existing unresolved-call
error).

`epsilon check lib/Катунь.eps` passes, as a CLI test, and
`epsilon run lib/Катунь.eps` ends with `R_FELL_OFF_END`. `СВ` = 2 is tested in
`tests/test_cli.sh` with `/dev/full` where that exists.

---

## Left to the builder

- The exact text of diagnostics.
- Internal structure of `header.c` and `feature.c`.
- How adjacency of an id's tokens is checked.
- The EPSILON code of `lib/Катунь.eps`, within the fixed points above.
- Whether C identifiers (`Profile`, `profile.c`) are renamed to "machine".
- Splitting each step into plan tasks.

## Calls made in this design, for Alex to check

1. `--machine` replaces `--profile` (approved by Alex), and `--print-config`
   prints `language:` and `machine:`.
2. A malformed command line is a usage error (exit 64); any problem with the
   configuration, from a flag or the header, is a translation error (exit 1).
   An unknown `--machine` therefore exits 1, where an unknown `--profile`
   exits 64 today.
3. The old ids stop working in step 1; tests and documents are updated, and
   `docs/portable-45.md` becomes `docs/fesm.md`. Corpus directory names stay.
4. A command's fields accept whatever an assignment accepts in the same role.
5. `R_BAD_CHARACTER` and `E_LIBRARY` (a needed file that cannot be read, or
   a `библиотека` name that is not the file's name) are new codes.
6. An unused output field prints as `_` in the IR listing.
7. A complete string outside `строки` is `E_BAD_CHAR`, as a double quote is
   today; an unclosed one becomes `E_UNTERMINATED_QUOTE`.
8. Each string in the program is its own stored text; stored data sits
   between the call temporaries and the heap and is writable.
9. The default library directory is an absolute path fixed at build time;
   `--library-path` and then `EPSILON_LIB` are searched before it (Alex's
   decision; the variable's name is mine).
10. A file may declare `библиотека NAME-N;` (Alex's decision): optional, both
    parts required, the name checked against the file name. There is no
    library kind; a needed file's `машина`
    and `язык` are requirements only if stated.
11. A needed file is spliced, in full, after the program's `начало`; files it
    needs come first; a cycle is an error.
12. `SrcLoc` gains a `file` field; library locations print the file's path.
13. `ь` names are private to their file (Alex's decision), implemented on
    tokens before expansion. The old prohibition remains only under
    `--strict-1972`, and one corpus program changes its arguments for that.
14. `КЛ` uses full-word elements, so an invalid character fails at the
    printer, not when appended.
