# Input: a reader command and the `input`/`output` library: design

**Status: approved by Alex, 2026-11-21.**

## Intent

Nothing can enter a `ФЭСМ` program today. The authors' 1973 programs call
the standard procedures `input` and `output` (PR74 pp. 425, 428–433). Alex
wants input with the same layering as output, and `input`/`output` close
enough to the historical ones that the ESEL compiler and interpreter can
each be run, with files carrying data from one to the other.

## Decisions already made (Alex, 2026-11-21)

- A reader machine command, the twin of the printer.
- A library in EPSILON providing `input` and `output` in the two-argument
  form only: a pointer to the first cell and a length in cells
  (PR74 p. 432). The one-argument calls of the listings get a length added
  in our extracts.
- Cells travel as text, one cell per line of 15 octal digits.
- Running the two ESEL programs as a pipeline is not required; separately,
  with temporary files between, is enough.
- Line and number reading for new programs is not part of this. The reader
  command is enough to write it later.
- The library is `ВводВывод-1`; its status scalar is `СВВ`.
- No third argument for a channel or file handle. If channels come, they
  come as a selecting procedure in a later version of the library, in the
  manner of Katun's `КАНАЛ`, and through the spare field of each command
  (written `0` today, so 0 stays the standard channel). `input` and `output`
  keep two arguments.

## Non-goals

- The one-argument forms, or one name with two arities.
- Reading ESEL source as plain text. A test supplies the program already
  encoded as cells.
- Files, or any stream but standard input and standard output.
- The procedures of KR72 listing 22 (`ввод`, `текст`, `лента`).

## Approaches

| | | Verdict |
|---|---|---|
| **Command plus library** | One reader command; `input`/`output` written in EPSILON over reader and printer | **Chosen**: the layering output already has; no C code knows the library |
| Runtime service | `input`/`output` implemented in C and bound to names | Rejected: a second mechanism beside machine commands |
| Word-level commands | Commands that transfer whole cells | Rejected: the format would live in C, and text reading would need a second command anyway |

## Design

### The machine: `ФЭСМ-3`

`ФЭСМ-3` is `ФЭСМ-2` plus one command. It replaces version 2; no earlier
version is kept. `lib/Катунь.eps`, the tests and the documents move to it.

| Command | Fields | Meaning | Result |
|---|---|---|---|
| `(2, 0, 0, r)` | `a1`, `a2` unused. `a3` = `r` | Takes the next character from standard input, decoded from UTF-8 | `r` is its code point, or one of the values below |

| `r` | When |
|---|---|
| 0 … 1 114 111 | A character |
| 1 114 112 | End of input. Every later command gives the same |
| 1 114 113 | A byte that is not part of valid UTF-8. One such value per byte; reading continues after it |
| 1 114 114 | The input device failed. Every later command gives the same |

- The command never ends the program: everything that can go wrong is a
  condition of the outside world and is reported in `r`.
- Before waiting for input, the printer transmits what it holds, so a
  prompt without a line break is seen.
- This command is the only way anything enters the machine.
- The IR does not change: the generic `cmd` instruction carries it.

### The library

`ВводВывод-1`, file `lib/ВводВывод.eps`. It needs `машина ФЭСМ`, is written in EPSILON, and keeps
everything but the names below private (`ь`).

| Name | Kind | Meaning |
|---|---|---|
| `output(p, n)` | closed procedure | Writes cells `p` … `p+n−1`, each as one line |
| `input(p, n)` | closed procedure | Reads `n` lines into cells `p` … `p+n−1` |
| `СВВ` | scalar | Status of the last call: состояние ввода-вывода. It begins with `СВ`, as the scalars that connect a program to the standard procedures do in the 1972 manual |

**Format.** A cell is 15 octal digits, most significant first, then a line
break. Nothing else: no spaces, no sign, no shorter lines.

**`СВВ` after a call**

| Value | Meaning |
|---|---|
| 0 | Done |
| 1 | `input`: the input ended before `n` cells |
| 2 | `input`: a line that is not 15 octal digits |
| 3 | `output`: the printer failed. `input`: the input device failed |

- On a non-zero status the call stops there. Cells already read keep their
  new values; the rest are untouched.
- `n` = 0 does nothing and gives 0.
- Each cell read is written whole, so all its bits are defined.
- A bad address, or `output` of a cell never assigned, fails as any such
  access does. An extract therefore passes the filled length or clears its
  vector first.
- A vector's bare name is the pointer: `output(record, n)`.

**Running the ESEL programs.** Output and printed text share standard
output, so a program that both prints and calls `output` mixes them; the
ESEL programs do not print.

```
epsilon run compiler.eps  < program.cells  > handoff.cells
cat handoff.cells data.cells | epsilon run interpreter.eps
```

### Tests

- The corpus runner feeds `NAME.in`, if it exists, to the program as
  standard input; otherwise the input is empty.
- Unit tests for the command's four kinds of result; corpus group
  `lib-vvodvyvod` for the library: a round trip, each
  status value, `n` = 0.

### What changes

- `src/machine.c`: `ФЭСМ-3`, the command row. `src/vm.c`: operation 2.
  `src/backend.c`: the backend's machine version.
- `lib/ВводВывод.eps`; `lib/Катунь.eps` (machine version).
- `tests/run_corpus.sh`: the `.in` file.
- Documents: `docs/machines.md`, `docs/fesm.md`, a contract `docs/vvodvyvod.md`
  in the manner of `docs/katun.md`, `docs/README.md`, `README.md`,
  `AGENTS.md`, and a row in `docs/upstream.md` (LS §8 and PE §5.1 record two
  calling forms and leave everything else open; here: two arguments, cells
  as octal lines, the status scalar).

## Left to the builder

- How the VM decodes UTF-8 across buffer boundaries.
- The private procedures inside the library.
