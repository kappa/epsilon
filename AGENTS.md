# AGENTS.md

`epsilon` is a translator for EPSILON, a 1972 systems language reconstructed
from its reference manual. It checks source and runs it on a deterministic
45-bit virtual machine. Pure C11 with libc and POSIX, about 3,500 lines.

## Read first

| Document | Use it for |
|---|---|
| `docs/README.md` | The list of all documents, with what each is and whether it is implemented |
| `docs/EPSILON-Language-Specification-v0.1.md` ("LS") | The language. Binding authority for behaviour |
| `docs/EPSILON-Profiles-and-Extensions-v0.1.md` ("PE") | Profiles, extensions, the roadmap (§8), conformance corpus layout |
| `docs/program-header.md` | The header before `начало`: entries, ids, must-understand, the command line |
| `docs/machines.md` | What a machine is: command sets (none, opaque, defined), the four-field command form, backends belong to one machine |
| `docs/fesm.md` | The machine ФЭСМ-2: every choice this implementation made where LS leaves a gap, with failure codes; its machine commands; what a ФЭСМ backend must provide |
| `docs/ir.md` | The IR and the instructions a backend must implement |
| `README.md` | CLI usage |

All documents live under `docs/`. When you add, rename, remove or change the
status of one, update `docs/README.md` in the same change.

The specs are large. Search them for the section you need instead of reading
them whole. Cite sections as `LS §7.8`, `PE §4.1`.

## Commands

```sh
make                 # build/epsilon, with cc -O2 -Werror
make test            # unit tests (clang + ASan/UBSan), corpus, CLI tests; about 8 s
make test T=vm       # only tests/test_vm.c (skips corpus and CLI)
make lint            # cppcheck and clang-tidy; fails on any finding not suppressed
make clean

./build/epsilon run --dump s tests/corpus/core-1972/sum55.eps    # prints s=55
./build/epsilon ir FILE              # IR listing
./build/epsilon tokens --expanded FILE
./build/epsilon check --machine М220 FILE
./build/epsilon --print-config FILE  # the configuration FILE's header resolves to
```

`make test` needs clang, because gcc's sanitizer runtimes are not installed
on the development machine. `make test TEST_CC=gcc` works where they are.

A change is done when `make`, `make test` and `make lint` all pass with no
warnings and no stray output. Suppress a lint finding only after showing it is false or deliberate, and do
it inline, next to the code, with the reason: `/* cppcheck-suppress ID -- why */`
or `/* NOLINTNEXTLINE(check) */`. `.cppcheck-suppressions` and `.clang-tidy`
hold only project-wide policy (whole checks switched off, with reasons). A
cppcheck suppression that no longer matches anything fails `make lint`;
clang-tidy has no such check, so remove a `NOLINT` when you touch its line.

## State

Done (PE §8 steps 1–2):

- The core 1972 language: lexer, open-procedure expansion, parser, semantic
  checks, IR, VM.
- Machine `ФЭСМ-2` (formerly `portable-45@0.1`), executable, the default. It
  replaced `ФЭСМ-1`, which is no longer accepted. Its defined command set has
  one command, the printer `(1, x, 0, r)`: it sends code point `x` to
  standard output as UTF-8 and stores 1 in `r` if output has failed, else 0;
  a value that is not a Unicode scalar value is `R_BAD_CHARACTER`. A command
  lowers to the generic IR instruction `cmd`, which only the VM gives a
  meaning.
- Machines `М220-1`, `БЭСМ6-1`, `Минск22-1` (formerly `m220`, `besm6`,
  `minsk22`): check-only. They apply their historical restrictions and fail
  lowering with `P_NO_BACKEND`. The old ids and the options `--profile` and
  `--extension` are gone, with no aliases.
- The program header (`docs/program-header.md`): `язык`, `машина`,
  `описание`/`описания`, `нужно`; ids with an optional `-number` version;
  `--machine`, `--need`, `--print-config [FILE]`. Double-quoted strings are
  tokens, allowed in the header and, with `строки`, in the program text.
- The extension `строки-1` (`docs/strings.md`), the one row of
  `feature_table`, accepted on every machine. A string is an operand whose
  value is the address of its stored text: `1 + n` cells, the length and then
  one code point per cell. Lowering puts all texts in `IrProgram.data`
  (`ndata` cells), placed after the call temporaries and before the heap, and
  replaces each string by the immediate address of its text; the VM fills
  them in before the first instruction.
- CLI, conformance corpus (61 programs), docs.

Not started:

- Any other extension, any service or library. Every `нужно` and `--need`
  other than `строки` fails with `E_FEATURE_UNKNOWN`.
- From the header document: the entry `библиотека`, needing a file,
  `--library-path`, private `ь` names, and the rule that an extension applies
  only to the file whose header names it (there is only ever one file).
- The `Катунь` library (`docs/katun.md`; plan under
  `docs/superpowers/plans/`).
- Input. A program's output is the printer command and `--dump`.
- Planned next, in no fixed order: `aoc-io`, `signed-integers`, a hash-map
  library, an allocator, floating point, further backends (JavaScript, LLVM).

## Layout

Pipeline, one stage per file, driven by `translate()` in `src/translate.c`:

```
lexer.c → header.c → feature.c → expand.c → parser.c → sema.c → lower.c → backend.c → vm.c
tokens    Header     Config      tokens     AST        Sema     IrProgram
```

The header stage splits the tokens at the first `начало`; later stages see
only the program tokens and `Config.machine`.

| File | Role |
|---|---|
| `src/util.[ch]` | Arena allocator, `VEC_PUSH` vectors, UTF-8 helpers |
| `src/diag.[ch]` | `ErrCode` list, `SrcLoc`, `Diag`, `diag_fail` (longjmp), expansion notes |
| `src/profile.[ch]` | Machine table (`Profile`): word bits, arithmetic bits, name significance, restrictions, command set; `command_find` |
| `src/header.[ch]` | Header parser; `id_parse` |
| `src/feature.[ch]` | `feature_table`; `config_resolve` merges header and command line into a `Config` |
| `src/token.h`, `src/lexer.c` | Tokens; Unicode operators and their ASCII aliases |
| `src/expand.[ch]` | Open procedures, expanded as token text before parsing |
| `src/ast.h`, `src/parser.c` | AST and recursive-descent parser |
| `src/sema.[ch]` | Symbols, storage numbering, kind checks, profile restrictions |
| `src/ir.[ch]` | IR types and `ir_print` |
| `src/lower.[ch]` | AST + Sema → `IrProgram` |
| `src/vm.[ch]` | The ФЭСМ virtual machine |
| `src/backend.[ch]` | Backend registry, each backend naming one machine and version (`vm` for `ФЭСМ-2` only); `backend_find(machine, name)`; `--dump` output |
| `src/main.c` | CLI |

Tests:

| Path | What |
|---|---|
| `tests/test.h`, `tests/harness.c` | Minimal harness: `TEST`, `RUN`, `CHECK`, `CHECK_U64`, `CHECK_STR` |
| `tests/helpers.[ch]` | `t_err`, `t_sel`, `t_kinds`, `t_expanded`, `t_parse`, `t_run`, `t_run_with`, `t_run_out` (captures printer output), `t_loc`, `t_msg` |
| `tests/test_*.c` | One binary per stage; each has its own `main` listing its `RUN` lines. `test_header.c` covers the header and `config_resolve` |
| `tests/corpus/<group>/*.eps` + `.expect` | Conformance corpus (PE §7), run by `tests/run_corpus.sh` against `build/epsilon`. Group `header` holds the header programs, `ext-strings` the `строки` extension programs; `profile-portable-45` and `profile-m220` keep their old names |
| `tests/test_cli.sh` | CLI behaviour and exit codes |

A corpus `.expect` file:

```
source: LS §7.12
args: run --dump s
exit: 0
stdout: s=55
```

For a failing program use `stderr: E_CODE` (the code must appear in stderr).

## Conventions

- **C11, libc and POSIX only.** No other dependency and no generated code.
  The translator need not build on non-POSIX systems. Keep a POSIX call in
  the one file that needs it, with its feature-test macro.
- **Errors.** Translation stages do not return error codes: they call
  `diag_fail(d, CODE, loc, fmt, …)`, which longjmps to `translate()`. The VM
  returns an `ErrCode` instead and never longjmps.
- **Error codes are API.** Tests and the corpus match on the code name, not
  the message. Add a code to `ERR_CODES` in `src/diag.h`; its prefix selects
  the class: `E_` translation error, `P_` profile error, `R_` runtime failure,
  `W_` warning. Do not rename or reuse an existing code.
- **Exit codes.** 0 success, 1 translation error, 2 runtime failure or write
  error, 64 usage error. A write error on standard output gives 2 even if the
  program saw it through the printer's result and reached `стоп`.
- **Memory.** Everything a translation produces lives in one arena; nothing is
  freed individually. The VM owns its memory with `malloc` and `vm_free`.
- **No undefined behaviour passes silently.** Where LS leaves a case
  undefined, ФЭСМ fails with a named `R_` code. Never truncate, wrap or
  zero-fill. A new such decision gets a row in `docs/fesm.md`.
- **The IR is the backend boundary.** `ir.h` includes no AST or Sema header,
  and a backend sees only the `IrProgram` and `RunOpts`. Keep it that way.
  `ir_print` output is pinned by tests; update `docs/ir.md` with any IR change.
- **Tests.** Write the failing test first. Keep tests minimal: one behaviour
  each, asserting on error code, location or dumped values. A language-level
  behaviour also gets a corpus program with its spec reference in `source:`.
- **Comments.** Only where the code cannot say it: a spec reference, an
  invariant, a non-obvious order. No narration.
- **Source text.** EPSILON source is UTF-8 with Cyrillic keywords (`начало`,
  `конец`, `стоп`, `на`, `да`, …). Latin and Cyrillic look-alikes are distinct
  names; mixing them draws `W_CONFUSABLE`.

## Things that will surprise you

- **Open procedures are macros.** They are substituted on tokens before the
  parser runs, so the parser, sema and IR never see them. Tokens produced by
  an expansion carry `loc.exp`, an index into `Diag.exps`, which drives the
  "expanded from" notes.
- **Arithmetic is 36-bit, words are 45-bit.** `+ − × /` reject operands or
  results above 2³⁶−1 (`R_ARITH_RANGE`); bitwise operators, shifts and
  comparisons use the full word. Subscript sums are exempt. The limit is one
  field in the machine table.
- **There are no negative numbers.** `a − b` with `a < b` is `R_NEGATIVE`.
- **Lists are heap-allocated when their declaration executes**, each time it
  executes, and never freed. A list header is a plain cell holding an address;
  there is no per-list bounds check.
- **Definedness is per bit.** A partial read needs all its bits written; a
  whole-word read needs at least one, and sees the rest as zero.
- **Closed-procedure formals are static cells.** No data stack; recursion
  overwrites the caller's formals. Actuals are copied through temporaries when
  there are two or more.
- **Jumping out of a closed procedure abandons the call** (LS §7.8). The VM
  pops return frames using the body ranges in `IrProgram.procs`. Any new
  backend must do the same.
- **Limits.** Source 16 MB; open-procedure nesting 256; closed-procedure
  description nesting 256 (`E_NESTING`); 4M tokens copied during expansion
  (`E_OPEN_SIZE`); call depth 1024; memory 1,048,576 words by default.
- **Historical machines do not enforce their alphabets**, only the
  restrictions listed in `docs/fesm.md`.
- **Machines are still `Profile` in the code.** `src/profile.c`,
  `profile_find`, `P_` codes and the message `profile error` keep the old
  word; documents say "machine".
- **The printer transmits on a line break.** The VM flushes the stream after
  code point 10; other characters wait in the stdio buffer until a line
  break, a full buffer or the end of the run. A printer failure therefore
  reaches the program as `r` = 1 on the command that sends the line break
  (or later), and a failure at the end of the run is the write error, exit 2.
  `--dump` lines follow the printed output on the same stream.
- **A backend belongs to one machine version.** `Backend` names its machine
  and version, and `backend_find(machine, name)` matches both. A new version
  of a machine has no backend until one is registered for it. "Check-only"
  just means no backend is registered; `Config.has_backend` records it.
- **Each string is its own text.** Equal strings are not merged, and an
  open procedure that copies a string makes a new one at each place it
  lands. `"я" = "я"` compares two different addresses.
- **Stored texts are writable memory.** They are ordinary defined cells, so
  a program may change them through a list; executing the statement again
  does not restore or recreate the text. `--memory` must hold them as well as
  the static cells, else `R_OUT_OF_MEMORY` before the first instruction.
- **Nothing in a header is skipped.** An unknown entry, name or version is a
  translation error. A name from a flag has no position and is reported as
  `command line: error[…]`.

## Known gaps

Real, small, deliberately left:

- A single 45-bit field is read as a whole word, so it needs only one defined
  bit, not all of them.
- A call to an open procedure with an empty body is accepted without a
  following separator (`m стоп`).
- The `E_OPEN_SIZE` test peaks near 700 MB under ASan.
- Host allocation failure in the VM (`R_OUT_OF_MEMORY`) has no test.
- `IrProgram.exps` is filled but the VM backend reads expansions from `Diag`.
- `R_RETURN_WITHOUT_CALL` is reported at the procedure header, not the `конец`.
- The corpus runs against the optimised build, not the sanitized one.

## Adding things

- **A language check:** `sema.c` (or `parser.c` for syntax), a code in
  `diag.h` if none fits, a unit test, a corpus program.
- **A machine:** a row in `src/profile.c`; restrictions are checked in
  `sema.c`; document it in `docs/fesm.md`.
- **A built-in feature** (extension, service or library): a row in
  `feature_table` (`src/feature.c`), then the behaviour it enables.
- **An instruction or operand kind:** `ir.h`, `ir_print`, `lower.c`, `vm.c`,
  `docs/ir.md`, tests in `test_lower.c` and `test_vm*.c`.
- **A machine command:** a row in the machine's command set
  (`fesm_commands` in `src/profile.c`), a case for its operation code under
  `I_CMD` in `src/vm.c`, a row in the command table of `docs/fesm.md`.
  Adding, removing or changing a command makes a new version of the machine
  (`docs/machines.md`).
- **A backend:** implement `Backend.run` and add it, with its machine and
  version, to the `backends` table in `src/backend.c`. Follow "What a ФЭСМ
  backend must provide" in `docs/fesm.md`.
- **An extension (PE §3):** a row in `feature_table`, as `строки` has, and
  the behaviour it enables, tested on whether the configuration selects it.
  Selection (`нужно`, `--need`, `config_resolve`) and `--print-config` need
  no change.
