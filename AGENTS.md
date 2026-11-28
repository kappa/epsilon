# AGENTS.md

`epsilon` is a translator for EPSILON, a 1972 systems language reconstructed
from its reference manual. It checks source and runs it on a deterministic
45-bit virtual machine. Pure C11 with libc and POSIX, about 4,900 lines.

## Read first

| Document | Use it for |
|---|---|
| `docs/README.md` | The list of all documents, with what each is and whether it is implemented |
| `docs/upstream.md` | How to read LS and PE: they come from outside, are never edited, and our documents override them. Lists every difference |
| `docs/EPSILON-Language-Specification-v0.4.md` ("LS") | The language. Binding authority for behaviour |
| `docs/EPSILON-Profiles-and-Extensions-v0.4.md` ("PE") | Proposed architecture: profiles (our machines), extensions, services, libraries, conformance corpus layout |
| `docs/program-header.md` | The header before `начало`: entries, ids, must-understand, needing a file, private `ь` names, clashes between files, the command line |
| `docs/extending.md` | How to add a library or a language extension: the two kinds, the rules of each, what must accompany it |
| `docs/katun.md` | The library Katun: the contract `lib/Катунь.eps` implements |
| `docs/vvodvyvod.md` | ВводВывод, input and output: the text layer of characters and lines, the raw layer `ВВОД`/`ВЫВОД` (`input`/`output`) of bytes, `СВВ`, `СЧВВ` |
| `docs/sys72.md` | Programs taken from the 1972 monograph [SYS72]: what is in the corpus, how print notation is written here, every change |
| `docs/esel.md` | The authors' ESEL compiler and interpreter as corpus programs: how to run them, ESEL's coding, every change to the printed listings |
| `docs/cells-words-characters.md` | The four terms that get mixed up in input and output (cell, word, character, byte), and what each means here |
| `docs/machines.md` | What a machine is: command sets (none, opaque, defined), the four-field command form, backends belong to one machine |
| `docs/fesm.md` | The machine ФЭСМ-4: arithmetic, memory, every case LS leaves undefined with its failure code; its machine commands; data words; what a ФЭСМ backend must provide |
| `docs/source-text.md` | How source is read on every machine: encoding, letters, reserved words, English spellings, ASCII aliases, spaces inside names and numbers, numbers with a radix prefix |
| `docs/translator.md` | The translator whatever the machine: resolved configuration, its own rules and limits, diagnostics, exit codes |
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
./build/epsilon ir FILE              # IR listing with comments: "; FILE" where each file's code begins, procedure names on calls, variable names at first use; --lines gives "; PATH:LINE" per source line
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

Done:

- The core 1972 language: lexer, open-procedure expansion, parser, semantic
  checks, IR, VM.
- Machine `ФЭСМ-4` (formerly `portable-45@0.1`), executable, the default. It
  replaced `ФЭСМ-3` and the versions before it, which are no longer
  accepted. Its defined command set has eight commands. Four move data:
  the printer `(1, x, k, r)` sends code point `x` as UTF-8 (not a Unicode
  scalar value: `R_BAD_CHARACTER`); the reader `(2, 0, k, r)` gives the
  next character, 1114112 at the end, 1114114 on a failure, and for a byte
  that is not valid UTF-8 U+FFFD, or 1114113 under `run --undecodable
  stop`; the byte printer `(3, x, k, r)` sends one byte (above 255:
  `R_BAD_BYTE`); the byte reader `(4, 0, k, r)` gives 0–255, 256 at the
  end, 257 on a failure. The second field `k` is a channel: 0 standard
  input, 1 standard output, 2 standard error, 3–63 files. Four are for files:
  `(5, p, m, r)` opens the file named by the stored text at `p` in mode 1–4
  and gives its channel or 0; `(6, 0, k, r)` closes; `(7, n, k, r)` moves to byte `n` from the
  start; `(0o10, 0, k, r)` tells. Operation codes are octal unless prefixed, so
  the eighth command is `0o10`; a bare `10` works and draws `W_OCTAL`. No command fails for a condition of the outside world.
  Mixing characters and bytes on one channel is not promised to work. A
  command lowers to the generic IR instruction `cmd`, which only the VM
  gives a meaning.
- Machines `М220-1`, `БЭСМ6-1`, `Минск22-1` (formerly `m220`, `besm6`,
  `minsk22`): check-only. They apply their historical restrictions and fail
  lowering with `M_NO_BACKEND`. The old ids and the options `--profile` and
  `--extension` are gone, with no aliases.
- The program header (`docs/program-header.md`): `язык`, `машина`,
  `описание`/`описания`, `библиотека`, `нужно`; ids with an optional
  `-number` version; `--machine`, `--need`, `--print-config [FILE]`.
  Double-quoted strings are tokens, allowed in the header and, with `строки`,
  in the program text.
- Needed files. A `нужно` name that is not in `feature_table` is the file
  `NAME.eps` or `NAME.эпс` (in one directory `.eps` first), matched byte for
  byte, in each `--library-path DIR`, then each
  directory of `EPSILON_LIB`, then the default directory `EPSILON_LIBDIR`
  (the Makefile sets it to the absolute path of `lib/`). Each file is lexed
  and its header read like a program's, its own needs loaded first, and its
  body spliced in after the program's `начало`; a file is identified by
  device and inode and included once. `библиотека NAME-N;` is optional, must
  name its file, and is what `нужно NAME-N` checks. Errors: `E_LIBRARY`
  (unreadable, wrong `библиотека` name), `E_FEATURE_DEPENDENCY` (cycle,
  chain over 256), `E_FEATURE_UNKNOWN` with a case hint, `E_FEATURE_CONFLICT`
  (another machine or language). `--print-config` lists them on `libraries:`.
  A name in `feature_table` must have its file as well (`lib/строки.eps`),
  with `библиотека NAME-N` at the row's version and an `описание`, else
  `E_LIBRARY`: the row applies to the file that asked, and the file is
  loaded like any other (`docs/program-header.md`, "A feature in two
  parts").
- Per-file rules. An extension applies only to the file whose header names
  it (`строки` is checked per token's file). Names beginning `ь`/`Ь` are
  private to their file, in every file, of every kind including code names;
  `--strict-1972` keeps `E_RESERVED_NAME`. Any other name is one name across
  files, and a clash between files is `E_DUP_NAME` in the file loaded later,
  citing the other.
- The feature `ВводВывод-1` (`docs/vvodvyvod.md`), in two parts, on the
  model of Perl: text with `readline`/`print`, raw bytes with
  `sysread`/`syswrite`. In `lib/ВводВывод.eps`, in EPSILON, the text
  layer, on characters: `ВВОД СИМВОЛА(x)` gives the next character or
  `КОНЕЦ ВВОДА`; `ВВОД СТРОКИ(p, m)` reads one line as a stored text, a
  longer line cut with `СВВ` 4 and its rest left waiting; `ВВОД ПОЛЯ(p, m)`
  reads the next field of a line, an empty one at the line's end;
  `ВВОД ЧИСЛА(x)` reads the decimal number standing here, its digits
  counted in `СЧВВ`, and does not cross a line break; `ВЫВОД СИМВОЛА(x)`
  and `ВЫВОД СТРОКИ(p)` stop at a value that is not a character (`СВВ` 6).
  In the translator, `src/construct.c`, the raw layer, on bytes:
  `ВВОД(v, n)` and `ВЫВОД(v, n)`, also spelt `input` and `output`, become
  loops over `n` elements of the vector `v`, over the syllables of `n`
  words for a vector of words, or over `n` cells from an address. Each
  element or syllable travels as the bytes its declared width needs, most
  significant first: 1 up to 8 bits, 2 up to 16, 6 for 45. Output never
  refuses a value; input bytes that exceed the width give `СВВ` 5, input
  ending inside an element 7. `СЧВВ` counts what a transfer moved. Files:
  `ФАЙЛ(имя, режим, к)`, `ЗАКРЫТЬ ФАЙЛ(к)`, `КАНАЛ ВВОДА(к)` and
  `КАНАЛ ВЫВОДА(к)` to select the current channels, which are state in the
  library, `КАНАЛЫ(в, ы)` to learn them, `ПЕРЕМОТАТЬ`, `ПОЗИЦИЯ`.
- The library `Катунь-1` (`docs/katun.md`): `lib/Катунь.eps`, written in
  EPSILON on `ВЫВОД СИМВОЛА` of ВводВывод, which it needs; it uses no
  machine command; its `КАНАЛ(k)` selects the output channel; `ЖУРНАЛ`
  ends a line like `СТРОКА` but sends it to standard error; the first
  argument of `ЧИСЛО` is how many last digits stand after a decimal point. No C code
  knows its name.
- Data words (`docs/fesm.md`, "Data words"): on ФЭСМ a label that is read,
  assigned or under `↑`, or that stands on numbers only, makes the
  parenthesised statements from it onward a data block, unless it is a jump
  target. `(n)` is a whole word, `(op, a1, a2, a3)` packs 9+12+12+12 bits,
  all octal unless prefixed. Sema finds the blocks (`Sema.words`, `Symbol.data`); lowering
  puts the words in `IrProgram.data` after the string texts and one
  `trap R_DATA_EXECUTED` where each block stands.
- The extension `строки-1` (`docs/strings.md`), a row of
  `feature_table`, on ФЭСМ only (its file names the machine and holds
  `КОПИЯ(откуда, куда, сколько)` and `СРАВНИТЬ СТРОКИ(а, б, итог)`). A string is an operand whose
  value is the address of its stored text: `1 + n` cells, the length and then
  one code point per cell. Lowering puts all texts in `IrProgram.data`
  (`ndata` cells), placed after the named storage and before the heap, and
  replaces each string by the immediate address of its text; the VM fills
  them in before the first instruction.
- CLI, conformance corpus (207 programs), docs.

Not started:

- Any other extension, any service, any other library. A `нужно` or
  `--need` name that is neither `строки` nor a file found in the library
  directories fails with `E_FEATURE_UNKNOWN`.
- Reading numbers with a sign or a fraction. `ВВОД ЧИСЛА` and
  `ВВОД СИМВОЛА` are enough to write it in EPSILON.
- A machine whose whole program is in memory and can modify itself
  (`docs/machines.md`, "Program representation").
- Planned next, in no fixed order: `aoc-io`, `signed-integers`, a hash-map
  library, an allocator, floating point, further backends (JavaScript, LLVM).
  `ВводВывод` gives characters, lines, fields and unsigned decimal
  numbers; `aoc-io` still stands for other text input. PE §5.2
  suggests the allocator can be a library in EPSILON over vectors and their
  heads, not an extension or a service.

## Layout

Pipeline, one stage per file, driven by `translate()` in `src/translate.c`:

```
lexer.c → header.c → feature.c → (join) → expand.c → construct.c → parser.c → sema.c → lower.c → backend.c → vm.c
tokens    Header     Config      tokens     AST        Sema     IrProgram
                     └ library.c: find and read each needed file, which is lexed and its header read in turn
```

The header stage splits the tokens at the first `начало`. `join_spaced`
(`src/lexer.c`) then joins names and numbers written with spaces, in each
file's program text and never in a header. `config_resolve`
loads the needed files into `Config.needed`, and `translate()` splices their
bodies in after the program's `начало`. Later stages see only the spliced
program tokens, `Config.machine`, and the file of each token's `loc`.

| File | Role |
|---|---|
| `src/util.[ch]` | Arena allocator, `VEC_PUSH` growable arrays, UTF-8 helpers |
| `src/diag.[ch]` | `ErrCode` list, `SrcLoc`, `Diag`, `diag_fail` (longjmp), expansion notes |
| `src/machine.[ch]` | Machine table (`Machine`): word bits, arithmetic bits, name significance, restrictions, command set; `command_find` |
| `src/header.[ch]` | Header parser; `id_parse` |
| `src/feature.[ch]` | `feature_table`; `config_resolve` merges header and command line into a `Config` and loads the needed files (`Needed`, in load order); `library_entry_check` |
| `src/library.[ch]` | The one file with directory and `stat` calls: `libpath_build` (search order), `library_find` (exact name, case hint), `source_read`/`library_read`, `file_key` (device and inode) |
| `src/token.h`, `src/lexer.c` | Tokens; Unicode operators and their ASCII aliases |
| `src/expand.[ch]` | Open procedures, expanded as token text before parsing |
| `src/construct.[ch]` | The translator part of `ВводВывод`: after expansion, rewrites each `ВВОД (v, n)` and `ВЫВОД (v, n)` (`input`, `output`) as EPSILON tokens, a loop over the library's private `ьВвЭл` or `ьВывЭл`, which move one element as bytes. Scans `список` declarations for element and syllable widths |
| `src/ast.h`, `src/parser.c` | AST and recursive-descent parser |
| `src/sema.[ch]` | Symbols, storage numbering, kind checks, machine restrictions |
| `src/ir.[ch]` | IR types and `ir_print` |
| `src/lower.[ch]` | AST + Sema → `IrProgram` |
| `src/vm.[ch]` | The ФЭСМ virtual machine |
| `src/backend.[ch]` | Backend registry, each backend naming one machine and version (`vm` for `ФЭСМ-4` only); `backend_find(machine, name)`; `--dump` output |
| `src/main.c` | CLI |
| `lib/Катунь.eps` | The library Katun, in EPSILON. `lib/` is the default library directory of a build |
| `lib/строки.eps` | The file of the built-in extension `строки`, with its procedures in EPSILON: `КОПИЯ` (cells, like `memmove`) and `СРАВНИТЬ СТРОКИ` |
| `lib/ВводВывод.eps` | The library part of `ВводВывод` |
| `examples/` | Programs that are not tests. `ascii_operators.eps` turns the eleven non-ASCII operators of a source text into their ASCII aliases (`test_cli.sh` runs it); `bitm_str_lab/` holds exercises |

Tests:

| Path | What |
|---|---|
| `tests/test.h`, `tests/harness.c` | Minimal harness: `TEST`, `RUN`, `CHECK`, `CHECK_U64`, `CHECK_STR` |
| `tests/helpers.[ch]` | `t_err`, `t_err_strict`, `t_sel`, `t_libs` (library directories for every later `t_sel`; default `lib/`), `t_kinds`, `t_expanded`, `t_parse`, `t_run`, `t_run_with`, `t_run_out` (captures printer output), `t_run_io` (also gives the program its standard input), `t_loc` (includes `file`), `t_msg` |
| `tests/test_*.c` | One binary per stage; each has its own `main` listing its `RUN` lines. `test_header.c` covers the header and `config_resolve`, `test_library.c` the file search, `test_needed.c` loading, splicing, per-file rules and clashes |
| `tests/lib/a`, `tests/lib/b` | Files for `test_library.c` (search order, both extensions, exact case, directories named `.eps`) |
| `tests/lib/c` | Needed files for `test_needed.c` and `test_cli.sh` |
| `tests/lib/f` | The files of the features in `test_header.c`'s own feature table; its bare `строки.eps` also serves `test_lower.c` and `test_parser.c` |
| `tests/lib/d`, `tests/lib/e` | `строки.eps` with a procedure, and one lacking `описание`: the file of a built-in feature, for the same two |
| `tests/corpus/<group>/*.eps` + `.expect` | Conformance corpus (PE §7), run by `tests/run_corpus.sh` against `build/epsilon`, which finds `lib/` through its built-in default (the runner unsets `EPSILON_LIB`). Group `header` holds the header programs, `ext-strings` the `строки` extension programs, `lib-katun` the Katun programs, `lib-vvodvyvod` the ВводВывод programs, `machine-fesm` and `machine-m220` the machine-specific ones, `english` the English spellings, `source-text` comments and numbers with a radix prefix, `pr74` extracts from the authors' 1973 programs (as printed, English keywords and spaced names) and their whole ESEL compiler and interpreter (`docs/esel.md`; `test_cli.sh` checks that the compiler's output is the head of `esel-interpreter.in`), `sys72` examples from the 1972 monograph (`docs/sys72.md`), `kr72` examples taken from the 1972 manual (the `source:` line gives the page; misprints are fixed, the lines around each fragment are ours) |
| `tests/test_cli.sh` | CLI behaviour and exit codes |

A corpus `.expect` file:

```
source: LS §7.12
args: run --dump s
exit: 0
stdout: s=55
```

For a failing program use `stderr: E_CODE` (the code must appear in stderr).
A file `NAME.out` beside the program is its exact standard output, in place
of `stdout:` lines, for output that is not lines of text.
A file `NAME.in` beside the program is fed to it as standard input; without
one the input is empty.

## Conventions

- **C11, libc and POSIX only.** No other dependency and no generated code.
  The translator need not build on non-POSIX systems. Keep a POSIX call in
  the one file that needs it, with its feature-test macro.
- **Errors.** Translation stages do not return error codes: they call
  `diag_fail(d, CODE, loc, fmt, …)`, which longjmps to `translate()`. The VM
  returns an `ErrCode` instead and never longjmps.
- **Error codes.** Tests and the corpus match on the code name, not the
  message. Add a code to `ERR_CODES` in `src/diag.h`; its prefix selects
  the class: `E_` translation error, `M_` machine error, `R_` runtime failure,
  `W_` warning. A code may be renamed, everywhere in one commit; never give
  an old name a new meaning.
- **Exit codes.** 0 success, 1 translation error, 2 runtime failure or write
  error, 64 usage error. A write error on standard output gives 2 even if the
  program saw it through the printer's result and reached `стоп`.
- **Memory.** Everything a translation produces lives in one arena; nothing is
  freed individually. The VM owns its memory with `malloc` and `vm_free`.
- **No undefined behaviour passes silently.** Where LS leaves a case
  undefined, ФЭСМ fails with a named `R_` code. Never truncate, wrap or
  zero-fill. A new such decision gets a row in `docs/fesm.md`; a rule that
  holds on every machine goes to `docs/translator.md` or `docs/source-text.md`.
- **The IR is the backend boundary.** `ir.h` includes no AST or Sema header,
  and a backend sees only the `IrProgram` and `RunOpts`. Keep it that way.
  `ir_print` output is pinned by tests; update `docs/ir.md` with any IR change.
- **Tests.** Write the failing test first. Keep tests minimal: one behaviour
  each, asserting on error code, location or dumped values. A language-level
  behaviour also gets a corpus program with its spec reference in `source:`.
- **Comments.** Only where the code cannot say it: a spec reference, an
  invariant, a non-obvious order. No narration.
- **LS and PE are upstream documents.** Never edit them; keep only the
  latest version of each. A decision of ours goes into our own documents,
  and a lasting difference gets a row in `docs/upstream.md`.
- **Vocabulary.** English terms follow the authors' own (LS Appendix D):
  `список` is a *vector*, its cell a *vector head*, `список слов` a *vector
  of words*, `слог` a *syllable*, `описание` a *declaration*. Not "list",
  "field" or "description". Two exceptions: the positions of a machine
  command are *fields*, and this program is a *translator*, not a compiler.
- **Source text.** EPSILON source is UTF-8 with Cyrillic keywords (`начало`,
  `конец`, `стоп`, `на`, `да`, …) or their English spellings (`begin`, `end`,
  `stop`, `goto`, `yes`, …), with no mode; mixing them in one file draws
  `W_MIXED_KEYWORDS`. Tests and documents use the Russian ones unless English
  is the point. A comment is `{ … }` (`docs/source-text.md`, "Comments"),
  skipped by the lexer, rejected under `--strict-1972`. Latin and Cyrillic look-alikes are distinct
  names; mixing them draws `W_CONFUSABLE`.

## Things that will surprise you

- **`0b…`, `0o…`, `0d…`, `0x…` are numbers, never names.** `join_spaced` turns a
  name that begins so into a `T_RADIX` token after joining (so `0x FF FF` is
  one number) and fails with `E_BAD_DIGIT` on a wrong digit; `number()` in the
  parser gives its value. `константа` and `код` take one too (bare digits
  there stay binary; a code with `*` is binary only, bare or `0b`), and so
  do operation codes and data words (bare numbers there stay octal). Under
  `--strict-1972` the token stays a program name (LS §3.5).
- **Two adjacent names are one name.** `id list` is `idlist` and `50 000` is
  50000 (`docs/source-text.md`, "Spaces inside names and numbers"). A missing
  operator between two names is therefore not a syntax error; `W_JOINED_NAME`
  and `W_JOINED_NUMBER` catch the likely slips. A joined token's text has no
  spaces, so every comparison and message uses the joined form. `Diag.joins`
  holds where such names start.
- **A parenthesised statement is a command or data, decided by its label's
  use anywhere in the program, or by holding only numbers under a label
  nothing jumps to.** `mark_uses` in `sema.c` walks the AST for
  labels standing where values do before the main check, so that symbols are
  still created in textual order. A command written directly after a data
  block belongs to the block. The parser keeps the raw tokens of every
  parenthesised statement (`Stmt.raw`); a one-field `(n)` has `nargs` 0.
- **An open procedure declared inside another is an ordinary declaration.**
  `define` in `expand.c` records it when the outer one is read and leaves it
  out of the outer body, so nesting has no meaning beyond where the text
  stands ([SYS72] §1.7.3.1).
- **`↑5` has an address.** A number, a constant or a code under `↑` gets a
  cell in `IrProgram.data` after the data words, one per distinct value;
  lowering emits a `move` of that address. Sema warns, `W_CONSTANT_ADDRESS`.
- **Open procedures are macros.** They are substituted on tokens before the
  parser runs, so the parser, sema and IR never see them. Tokens produced by
  an expansion carry `loc.exp`, an index into `Diag.exps`, which drives the
  "expanded from" notes.
- **Arithmetic is 36-bit, words are 45-bit.** `+ - × /` reject operands or
  results above 2³⁶-1 (`R_ARITH_RANGE`); bitwise operators, shifts and
  comparisons use the full word. Subscript sums are exempt. The limit is one
  field in the machine table.
- **There are no negative numbers.** `a - b` with `a < b` is `R_NEGATIVE`.
- **Vectors are heap-allocated when their declaration executes**, each time it
  executes, and never freed. A vector head is a plain cell holding an address;
  there is no per-vector bounds check.
- **Definedness is per bit.** A partial read needs all its bits written; a
  whole-word read needs at least one, and sees the rest as zero.
- **Closed-procedure formals are static cells.** No data stack; recursion
  overwrites the caller's formals. Actuals are assigned to the formals one by
  one, in order, so `П(q, p)` on formals `p`, `q` does not swap.
- **Jumping out of a closed procedure abandons the call** (LS §7.8). The VM
  pops return frames using the body ranges in `IrProgram.procs`. Any new
  backend must do the same.
- **Limits.** Source 16 MB, each needed file too; open-procedure nesting
  256; open- and closed-procedure declaration nesting 256 each (`E_NESTING`); a chain of
  needed files 256 deep (`E_FEATURE_DEPENDENCY`); 4M tokens copied during
  expansion, and in the program after the constructs are written out
  (`E_OPEN_SIZE`); 100,000 statements (`E_STATEMENTS`); call depth 1024; memory 1,048,576 words by
  default.
- **Historical machines do not enforce their alphabets**, only the
  restrictions listed in `docs/machines.md`.
- **Some corpus programs write files** under `build/`, named
  `corpus-*`; `make clean` removes them with the rest.
- **The printer transmits on a line break.** The VM flushes the stream after
  code point 10, and before a read of standard input when that is a
  terminal (`VmOpts.prompts`, set by the backend with `isatty`); other
  characters wait in the stdio buffer until a line break, a full buffer or
  the end of the run. A printer failure therefore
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
  a program may change them through a vector; executing the statement again
  does not restore or recreate the text. `--memory` must hold them as well as
  the static cells, else `R_OUT_OF_MEMORY` before the first instruction.
- **Nothing in a header is skipped.** An unknown entry, name or version is a
  translation error. A name from a flag has no position and is reported as
  `command line: error[…]`.
- **An empty needed file adds nothing, not even its `;`.** `lib/строки.eps`
  is not empty: it declares procedures, so a program that needs it has
  more statements, cells and instructions. Unit tests that count them
  (`test_lower.c`, `test_parser.c`) take the bare `tests/lib/f/строки.eps`.
- **A library is just a needed file spliced before the program.** There is
  no library kind. The bodies of `Config.needed` go in once, in order, right
  after the program's `начало`, each followed by a `;` located at that file's
  final `конец`. A needed file's statements therefore run first; one meant to
  be needed has no `стоп`, so run on its own it falls off the end
  (`R_FELL_OFF_END`), Katun included.
- **Every token knows its file.** `SrcLoc.file` indexes `Diag.files`; 0 is
  the main file. Messages print each location with its own file. `tokens
  FILE` shows only the main file; `tokens --expanded` shows the spliced
  program, a needed file's tokens as `PATH:LINE:COL`, the main file's as
  `LINE:COL`. Tokens copied by an open procedure keep the file of the
  procedure's declaration, actuals the file of the call.
- **Load order is not file numbering.** `Config.needed` is in load order,
  dependencies first, and that is the splice order. A file's number is given
  when its loading starts, before its own needs load: if А needs В, А is
  file 1 and В file 2, but В comes first. Sema ranks files by load order
  (`load_ranks`), the main file last.
- **A clash is reported in the file loaded later.** Within one file every
  check is as before; between files `clash()` in `sema.c` turns a
  redeclaration or incompatible use into `E_DUP_NAME` at the later file,
  citing the other. So a program that reuses a library name gets the error at
  its own line.
- **Private names are told apart in the key, never in the text.**
  `name_key` appends `NAME_MARK` (0xFF, never valid UTF-8) and the file
  number to a `ь` name of a needed file, after the machine's significant-
  prefix cut. The main file's names carry no mark. Token text, `IrSym.name`,
  `--dump` and messages show the name as written; `diag` strips marks from
  messages, and `IrSym.hidden` keeps `--dump` from finding a needed file's
  private names. `expand.c` compares text, so it checks the file itself.
- **Paths are escaped in messages, not in the prefix.** A path inside a
  message passes through `diag_path`, which writes non-UTF-8 bytes as
  `\xHH`, so a mark can only come from a key; the `PATH:LINE:COL` prefix is
  printed raw.

## Known gaps

Real, small, deliberately left:

- A single 45-bit syllable is read as a whole word, so it needs only one defined
  bit, not all of them.
- A call to an open procedure with an empty body is accepted without a
  following separator (`m стоп`).
- The `E_OPEN_SIZE` test peaks near 700 MB under ASan.
- Host allocation failure in the VM (`R_OUT_OF_MEMORY`) has no test.
- `IrProgram.exps` is filled but the VM backend reads expansions from `Diag`.
- `R_RETURN_WITHOUT_CALL` is reported at the procedure header, not the `конец`.
- The corpus runs against the optimised build, not the sanitized one.
- Only `ь` names have file scope; every other name is global, as in 1972.
- An extension that acts at run time, not only on how text is read, could not
  be confined to one file. None exists.
- A clash between files of two code names, or of two open procedures of the
  same name, is reported in the later file but cites no other location.
- `IrProgram` has no table of file names; the VM backend takes them from
  `Diag`, as it does expansions.
- `--print-config` does not show the extensions a needed file selects for its
  own text.

## Adding things

A library or a language extension: `docs/extending.md` has the full rules.

- **A language check:** `sema.c` (or `parser.c` for syntax), a code in
  `diag.h` if none fits, a unit test, a corpus program.
- **A machine:** a row in `src/machine.c`; restrictions are checked in
  `sema.c`; document it in `docs/machines.md`, or in a document of its own
  as `docs/fesm.md` if it runs.
- **A built-in feature** (extension or service): a row in
  `feature_table` (`src/feature.c`), then the behaviour it enables.
- **An instruction or operand kind:** `ir.h`, `ir_print`, `lower.c`, `vm.c`,
  `docs/ir.md`, tests in `test_lower.c` and `test_vm*.c`.
- **A machine command:** a row in the machine's command set
  (`fesm_commands` in `src/machine.c`), a case for its operation code under
  `I_CMD` in `src/vm.c`, a row in the command table of `docs/fesm.md`.
  Adding, removing or changing a command makes a new version of the machine
  (`docs/machines.md`).
- **A backend:** implement `Backend.run` and add it, with its machine and
  version, to the `backends` table in `src/backend.c`. Follow "What a ФЭСМ
  backend must provide" in `docs/fesm.md`.
- **Its file.** Every built-in feature needs `lib/NAME.eps` with
  `библиотека NAME-N` and `описание`; the body may be empty or hold the
  part of the feature written in EPSILON. The built-in part applies to
  the file's own text without being named.
- **An extension (PE §3):** a row in `feature_table`, as `строки` has, and
  the behaviour it enables, tested on whether the configuration selects it.
  Selection (`нужно`, `--need`, `config_resolve`) and `--print-config` need
  no change.
- **A library written in EPSILON:** a file `lib/NAME.eps` with
  `библиотека NAME-1;` and, if it uses machine commands, `машина`. Public
  names plain, everything else beginning `ь`; no `стоп`. A contract under
  `docs/` (as `docs/katun.md`), a corpus group `tests/corpus/lib-NAME/`.
  No C change: nothing in `src/` names a library.
