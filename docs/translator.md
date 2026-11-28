# The translator

**Status: implemented.**

What is true of the `epsilon` translator whatever machine is selected: the
configuration it reports, its own rules and limits, its diagnostics and exit
codes, and how it is tested. A machine's own behaviour is in its document
(`docs/fesm.md` for ФЭСМ; `docs/machines.md` for the others); how source
text is read is in `docs/source-text.md`.

## The resolved configuration

`epsilon --print-config` reports the resolved configuration (PE §6):

```
language: Эпсилон-1972
machine: ФЭСМ-4 (default)
extensions: (none)
services: (none)
libraries: (none)
backend: vm
```

The one built-in feature is the extension `строки-1` (`docs/strings.md`),
accepted on every machine. Any other name in `нужно` or `--need` is looked
for as a needed file in the library directories, and fails with
`E_FEATURE_UNKNOWN` if there is none (`docs/program-header.md`, "Needing a
file").

## Rules and limits on every machine

Where the language as LS states it leaves a choice, or where we depart from
it (`docs/upstream.md` lists the departures).

| Area | Rule | Code |
|---|---|---|
| Names beginning `ь` or `Ь` | Private to the file they are written in (`docs/program-header.md`, "Private names"), in the main file too. Under `--strict-1972` a value, program or code name beginning so is rejected at its declaration or first use (LS §3.5) | `E_RESERVED_NAME` |
| A name used in two files | One name. Declaring it again, of any kind, or using another file's procedure or label as a value, is a clash, reported in the file loaded later and citing the other (`docs/program-header.md`, "Names shared between files") | `E_DUP_NAME` |
| Open procedure declared inside another | An ordinary declaration, as in LS §7.9. One choice is ours: a formal of the outer procedure may not be mentioned inside it, where [SYS72] §1.7.3.1 would leave it a plain name | `E_OPEN_FORMAL_IN_INNER` |
| Formals of a closed procedure | A scalar, a word or a vector head. A label cannot be one, though LS §7.8 allows it | `E_KIND` |
| Subscripts and vector lengths | A number, a constant, a scalar, or also a whole word or a label that is data. LS §6.5 has only the first three; the authors' 1973 programs subscript by whole words, and their M-220 translator by labels of table words (`ТХ[R13]`, [SYS72] p. 70) | |
| Limits | Source ≤ 16 MiB (each needed file too); open-procedure nesting ≤ 256; open- and closed-procedure declaration nesting ≤ 256 each (`E_NESTING`); expanded program ≤ 4 000 000 tokens, counted after open procedures and again after the constructs of `ВводВывод` are written out; ≤ 100 000 statements, declared items and the statements of procedure bodies included; files needing files ≤ 256 deep | `E_SOURCE_TOO_BIG` (`E_LIBRARY` for a needed file), `E_OPEN_DEPTH`, `E_NESTING`, `E_OPEN_SIZE`, `E_STATEMENTS`, `E_FEATURE_DEPENDENCY` |

- `E_OPEN_SIZE` also caps the total number of tokens copied during
  substitution, not only the size of the expanded program, so chains of
  empty-bodied open procedures cannot run for unbounded time.
- `E_STATEMENTS` is there because of the translator's memory: without the
  limit a source file well inside 16 MiB ends in exhausted memory, not in a
  diagnostic. A statement is 224 bytes in the syntax tree, about 1.7 KB in
  all with its tokens and instructions; 100 000 statements `x:=1` need
  about 170 MB.
- A code or constant literal on the left of `:=` (`'+':=1`) is `E_SYNTAX`:
  the grammar requires a variable reference there.

## Diagnostics and exit codes

Every diagnostic carries a stable code: `E_…` core error, `M_…` machine error,
`R_…` runtime failure, `W_…` warning.

```
FILE:LINE:COL: error[E_DUP_NAME]: message
FILE:LINE:COL: note: in expansion of open procedure 'NAME'
```

One note line per open-procedure expansion level, innermost first, for at
most 8 levels; deeper chains end with one line
`FILE:LINE:COL: note: … and N more expansion levels` at the next unprinted
level. A duplicate name whose earlier declaration was copied by an expansion
cites the call of that expansion. LINE and
COL are 1-based; COL counts code points. The first error ends translation.

FILE is the file the position is in: the main file as named on the command
line, or a needed file at the path it was found at. A position inside a needed
file's open procedure, expanded in another file, is in the needed file. A
path inside a message writes each byte that is not valid UTF-8 as `\xHH`;
FILE itself is printed as given.

| Exit | Meaning |
|---|---|
| 0 | `стоп` reached with no printer failure, or the check passed |
| 1 | translation error (core or machine) |
| 2 | runtime failure, or a write error on standard output (`epsilon: write error on standard output` on stderr). A printer failure gives 2 even when the program handled it and reached `стоп` |
| 64 | usage error: unknown subcommand, option, backend or dump name; bad option value; malformed id on the command line; `--need` with `--strict-1972`; unreadable file |

## Testing

Unit tests are built with clang and `-fsanitize=address,undefined`
(`TEST_CC ?= clang` in the Makefile; `make test TEST_CC=gcc` works where gcc's
sanitizer runtimes are installed). `make test` also runs the conformance corpus
in `tests/corpus/` against the normal build of `build/epsilon`. Each corpus
case records the KR72 page or LS/PE section it is derived from.
