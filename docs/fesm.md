# The ФЭСМ-4 machine

The machine `ФЭСМ-4`, the default machine of the translator: its arithmetic,
its memory, what it does in every case the language leaves undefined, its
machine commands, its data words, and what a backend for it must provide.
None of this is a claim about historical EPSILON. ФЭСМ is the machine PE
calls `portable-45`.

Version 4 is version 1 with eight machine commands ([Machine
commands](#machine-commands)): the printer, added in version 2, the reader,
added in version 3, and in version 4 the byte printer and byte reader,
channels, and the commands that open, close and position files. Version 4
also changed what the reader does with input that is not a character. The translator keeps no earlier version: `машина ФЭСМ-3;` and the
ones before it are `E_FEATURE_UNKNOWN`. What a machine is, and the rules every command set
of this project follows, are in `docs/machines.md`.

This document is the resource and behaviour disclosure that LS §9.4 asks of an
implementation. It fills the "TBD" rows of PE §2 for the `epsilon` translator.
"LS" and "PE" are the upstream documents named in `docs/upstream.md`.

What holds on every machine is elsewhere: how source text is read in
`docs/source-text.md`, and the translator's own rules, limits, diagnostics
and exit codes in `docs/translator.md`.

## Decisions

| Area | Decision | Failure code |
|---|---|---|
| Word | 45 bits in a `uint64_t`; upper 19 bits always zero | |
| `+ - × /` | Both operands and the result must be ≤ 2³⁶-1 = 68719476735 | `R_ARITH_RANGE` |
| `-` below zero | Failure | `R_NEGATIVE` |
| `/` by zero | Failure; otherwise integer part of the quotient | `R_DIV_ZERO` |
| `& ∨ ⊕`, comparisons | Full 45-bit unsigned | |
| `← →` | The count is any operand, 0…45. A larger count is `E_SHIFT_COUNT` when it is a number, a constant or a code, else a failure at run time. Bits leaving the word are dropped, zeros enter; a count of 45 gives 0 | `E_SHIFT_COUNT`, `R_SHIFT_COUNT` |
| `↑` of a number, a constant or a code | The address of a cell that holds the value. Equal values share one cell, whatever they were written as. The cells follow the data words; they are ordinary writable memory, and writing one does not change the constant, only what the same address shows later. The M-220 translator shared such cells in the same way (procedure `КОНСТ`, [SYS72] p. 67). Taking such an address draws a warning | `W_CONSTANT_ADDRESS` |
| Value too wide for a syllable / vector element | Failure | `R_WIDTH_OVERFLOW` |
| Memory | Word-addressed. Address 0 is never valid. Cells 1…S are static: one per scalar, word and vector head, in textual order of first appearance (destination before right-hand side). The stored texts of strings (`строки`, `docs/strings.md`) follow in T cells S+1…S+T, then the data words ([Data words](#data-words)), one cell each, then the cells of addressed constants, all defined from the start and writable. The heap starts after them, bump-allocated, never freed. Default limit 1 048 576 words (`--memory`) | `R_OUT_OF_MEMORY` |
| Vector declaration | Allocates ⌈len / ⌊45/width⌋⌉ fresh cells each execution. Zero cells needed ⇒ head := 0 | |
| Element / syllable access | Element number 0 fails; the computed cell must lie in 1…heap top. No per-vector bounds check (heads are freely reassignable, LS §2.6) | `R_INDEX_ZERO`, `R_BAD_ADDRESS`, `R_SYLLABLE_INDEX` |
| Uninitialised storage | Per-bit "defined" mask. A whole-cell write defines all 45 bits; a syllable or element write defines only its bits. A read narrower than the word (a syllable, or a vector element narrower than 45 bits) fails unless all its bits are defined. A whole-word read (a scalar, word, vector head, element of a vector of words or 45-bit vector element) fails unless at least one bit is defined, and sees undefined bits as zero | `R_UNINIT` |
| `∈` on pattern of n bits | True iff value < 2ⁿ and `lo ≤ (value & mask) ≤ hi` | |
| Evaluation order | Right-hand side operands left to right, then destination subscripts | |
| Closed call | Each actual is assigned to its formal in turn, left to right (LS §7.8). Return stack depth 1024. Recursion runs mechanically on the shared global formals; no reentrancy is promised. A taken `на` or conditional jump whose target lies outside the body of the procedure on top of the return stack abandons that call (LS §7.8), repeatedly, until the target is inside the top call's body or the stack is empty | `R_CALL_DEPTH`, `R_RETURN_WITHOUT_CALL` |
| Reaching `конец*` | Failure | `R_FELL_OFF_END` |
| Step limit | `--max-steps N`, default unlimited | `R_STEP_LIMIT` |
| Machine commands | Only those of [Machine commands](#machine-commands); any other is rejected at translation | `M_COMMAND` |
| Labels as data | A label on a parenthesised word may be used as data and makes it a [data word](#data-words). Any other label used as data is rejected at translation | `M_LABEL_AS_DATA` |
| Reaching a data word | Failure | `R_DATA_EXECUTED` |
| Printer character | The value sent must be a Unicode scalar value: 0…0xD7FF or 0xE000…0x10FFFF | `R_BAD_CHARACTER` |
| Significant name length | Whole name | |

Further facts:

- `--memory N` makes cells 1…N usable. N must be a positive decimal number.
  A host allocation failure while growing memory within that limit is also
  `R_OUT_OF_MEMORY`, not a crash.
- `--max-steps N` fails on the instruction after the N-th; `--max-steps 0`
  means unlimited, the default.
- Syllable number 0 is `R_SYLLABLE_INDEX`, like a syllable number above the
  word's syllable count.
- Subscript sums and differences (`A[i+j]`, `A[i-j]`) are not subject to the
  36-bit arithmetic range. Only `R_NEGATIVE` (for a difference below zero) and
  the address check (`R_BAD_ADDRESS`) apply.

## Machine commands

A machine command is written where a statement can be, in the four-field
form of the M-220 (LS §7.11, `docs/machines.md`):

```
(op, a1, a2, a3)
```

| Field | Role |
|---|---|
| `op` | The operation code. Octal when written without a prefix, as on the M-220; with a prefix, as the prefix says (`docs/source-text.md`, "Numbers in another radix") |
| `a1`, `a2` | Inputs, read in this order before the command acts. A used input may be anything that can stand as an operand on the right of an assignment: a number, a value name, a vector element; not an expression such as `x+71`, `↑x` or `x←3` |
| `a3` | Output, written when the command completes. A used output may be anything that can stand on the left of an assignment |

An unused field is written `0`; anything else there is `M_COMMAND`.
An operation code the machine does not have is `M_COMMAND`. A used
output that is not storage is `E_KIND`. A label on a command is a jump target
only. A label that is used as data, or that stands on numbers only, makes its
statement a data word, not a command; see [Data words](#data-words).

ФЭСМ-4 has eight commands. The machine stands in an environment that gives
it two kinds of input and output: **characters**, which are Unicode code
points and nothing else, and **bytes**, the 8-bit units of every present-day
computer. A program needs both, and each has a command in each direction.
The rest open, close and position files.

The operation code is octal by default, so the eighth command written
without a prefix is `10`. The fields after it are ordinary operands, where
a number is decimal. Because the two readings meet in one statement, a
code without a prefix that would be another number in decimal draws
`W_OCTAL`; `0o10` or `0d8` says which is meant and is silent.

| Command | Meaning | Result | Failure |
|---|---|---|---|
| `(1, x, k, r)` | Sends the character whose Unicode code point is `x` to channel `k`, encoded as UTF-8 | `r` is 0, or 1 if the channel cannot be written or is known to have failed | `x` is not a Unicode scalar value: `R_BAD_CHARACTER` |
| `(2, 0, k, r)` | Takes the next character from channel `k`, decoded from UTF-8 | `r` is its code point, or 1 114 112 at the end of input, 1 114 114 if the channel cannot be read or failed; for input that is not a character, see below | None |
| `(3, x, k, r)` | Sends the byte `x` to channel `k` | `r` is 0, or 1 as for `(1, …)` | `x` is above 255: `R_BAD_BYTE` |
| `(4, 0, k, r)` | Takes the next byte from channel `k` | `r` is the byte, 0 … 255, or 256 at the end of input, 257 if the channel cannot be read or failed | None |
| `(5, p, m, r)` | Opens the file whose name is the stored text at address `p`, in mode `m` | `r` is the new channel, 3 or more, or 0 if the file was not opened | `p` is not the address of readable cells: as any such read |
| `(6, 0, k, r)` | Closes channel `k` | `r` is 0; 1 if `k` is not an opened file, and nothing has changed; 2 if it is closed but what it held could not be written | None |
| `(7, n, k, r)` | The next transfer on channel `k` will be at byte `n` from the start of the file | `r` is 0, or 1 if that cannot be done | None |
| `(0o10, 0, k, r)` | Tells where the next transfer on channel `k` will be | `r` is the byte number from the start, or a word of all ones, 35 184 372 088 831, if that cannot be told | None |

In every command the first field is an input or unused, the second an input,
the third the output. No command ends the program for a condition of the
outside world: a file that is missing, a channel that is not open, the end
of input and a failed device are all reported in `r`.

### Channels

A channel is a number that names a stream.

| Channel | Is |
|---|---|
| 0 | Standard input, for the two readers only |
| 1 | Standard output, for the two printers only |
| 2 | Standard error, for the printers only |
| 3 … 63 | Files the program has opened, numbered as they are opened; a closed number is given out again |

A channel is one stream. The numbers of the first three are the ones every
present-day system uses.

**Opening.** The name is a stored text (`docs/strings.md`): its length, then
one code point per cell. It is passed to the host as UTF-8 and means what
the host says it means; a relative name is relative to the directory the
translator was started in. The machine sets no limit on what may be opened:
whoever runs the program confines it, if they want to, by the means of the
host.

| Mode | Opens for | A file that exists | A file that does not |
|---|---|---|---|
| 1 | Input | Is read from its start | Not opened |
| 2 | Output | Loses its contents | Is created |
| 3 | Output, added at its end | Is kept | Is created |
| 4 | Both | Is kept, and both start at its beginning | Not opened |

The file is not opened, and `r` is 0, when the host refuses, when the name
is empty or longer than 4096 bytes or holds a value that is not a character
or is 0, when the mode is none of the four, or when 61 files are already
open.

**Positions are counted in bytes** from the start of the file, for the
character commands as well. Moving discards the end-of-input state, so a
file can be read again. Channels 0, 1 and 2 cannot be closed or positioned.
A file opened in mode 3 starts at its end, so its position then is its
length; whatever it is moved to, everything sent to it is added at the end.

**Transmission.** Channels 1 and 2 transmit at a line break sent as a
character, as described below for the printer. A file is transmitted when it
is closed, when its buffer fills, and at the end of the run; an opened file
is closed then if the program did not close it. If that closing cannot
write what the file still held, the run ends with a write error, exit 2,
as for standard output.

The two readers report the outside world and never end the program. The
character reader:

| `r` | When |
|---|---|
| 0 … 1 114 111 | A character |
| 1 114 112 | End of input. Every later command gives the same |
| 1 114 113 | Input that is not a character, when the machine is run to report it (below) |
| 1 114 114 | The input device failed. Every later command gives the same |

**Input that is not a character.** A program on ФЭСМ does not know about
bytes or encodings when it asks for characters, so what happens to a byte
that is not part of valid UTF-8 (overlong forms, surrogates and values above
U+10FFFF included) is a setting of the machine for the run, not something in
the program:

| Run with | The reader gives, once for each such byte |
|---|---|
| nothing, or `--undecodable replace` | 65 533, the replacement character U+FFFD |
| `--undecodable stop` | 1 114 113, which a program or library can tell from a character |

Reading continues after the byte in both cases.

**Characters and bytes are not meant to be mixed on one channel.** The
character reader takes a whole UTF-8 sequence and the byte reader one byte,
but a program that asks for both in turn, or sends both, gets no promise
about how they interleave. A channel is text or it is bytes.

The byte printer does not transmit at a line break; bytes are transmitted
when the buffer fills, before input from a terminal, and at the end of the run. A
failure is therefore usually learned late, and at the end of the run it is
the write error, exit 2. Channel 2 is the exception: a failure of standard
error reaches the program through `r` and nothing else, since there is
nowhere left to report it.

Before a reader waits on channel 0, the printer transmits what channel 1
holds, so that a prompt without a line break is seen. It does so only when
standard input is a terminal: with a file or a pipe there, nothing is
transmitted before a read.

On channels 1 and 2 the printer works by lines:

- Characters collect in the printer. Sending a line break (code point 10)
  transmits the line.
- A failure to transmit is therefore learned, at the latest, by the command
  that sends the line break; that command's `r` is 1, and the program goes
  on.
- Once the printer has failed it stays failed: every later command gives
  `r` = 1.
- The printer may transmit earlier than the line break, when its buffer fills.
  A failure is then reported by the command during which it was learned.
- Characters still in the printer when the program ends are transmitted then.
  A failure at that point is a write error on standard output, exit 2.
- Once the printer has failed, the run exits 2 with `epsilon: write error on
  standard output`, whenever the failure was learned and even if the program
  saw it in `r`, handled it and reached `стоп`.
- The behaviour is the same whether the output goes to a terminal, a file or
  a pipe.

The character is sent before the output is written. A command whose output
fails to be located or written, for instance `R_SYLLABLE_INDEX`, has already
printed its character. `--dump` lines come after everything the program
printed, on standard output.

```
начало
    x:=65;
    (1, x, 1, r);
    стоп
конец*
```

```sh
$ ./build/epsilon run --dump r print.eps
Ar=0
```

`check` and `ir` do not run the program and print nothing from it.

## Data words

EPSILON has no declaration that gives a vector initial contents. The authors'
programs keep constant tables in the program text as parenthesised words
under a label and reach them through the label (KR72 pp. 56–61; PR74 p. 426):

```
список сигнал [0×9];
сигнал := ↑СИГНАЛ;
на Д;
СИГНАЛ:
(055, 0450, 4405, 6057);
(063, 0610, 6205, 0054);
Д: a := сигнал[1];
```

On ФЭСМ the program is not in memory (`docs/machines.md`, "Program
representation"), so a parenthesised word is either a command or data, never
both. Which it is follows from how its label is used.

**What is a data word**

- A label is *used as data* when it stands where a value name can: read,
  assigned, or under `↑`.
- A label that is a jump target anywhere in the program stands on a command.
  Using it as data as well is `M_LABEL_AS_DATA`, reported at that use.
- A **data block** begins at a labelled parenthesised statement whose label
  is not a jump target and either is used as data or stands on numbers only
  (so a table that nothing reads is still a table). It runs through the
  parenthesised statements directly after it, labelled or not. It ends at the first statement of any other kind. A
  command written directly after a table is therefore part of the table;
  put another statement between them, an empty one will do (`;;`).
- Every word of a block is data. Every other parenthesised statement is a
  command.
- A jump to a label inside a block is `M_LABEL_AS_DATA`: the case of a word
  that is both data and a command belongs to a machine whose program is in
  memory (KR72 p. 37), which ФЭСМ is not.
- A parenthesised statement of one field that is in no block is `M_COMMAND`.

**The value.** A number in a data word is octal, as in both sources,
unless it has a prefix: `(0d10)` is ten, `(0xFF)` is 255, `(10)` is eight.

| Form | Value |
|---|---|
| `(n)` | `n`, at most 45 bits (15 octal digits) |
| `(op, a1, a2, a3)` | `op`·2³⁶ + `a1`·2²⁴ + `a2`·2¹² + `a3`; `op` at most 9 bits, each `a` at most 12, the M-220 layout |

Any other shape, a name in a field, or a digit 8 or 9 in a number without a
prefix is `E_SYNTAX`; a
number too wide for its place is `E_NUM_RANGE`. Spaces inside a number mean
nothing (`docs/source-text.md`), so `(210 026 222 141 120)` is one word.

**Storage and behaviour**

- The words of a block occupy consecutive cells in source order; blocks
  follow one another in source order, after the stored texts.
- The cells are defined before the first instruction and are ordinary
  writable memory. Writing one changes it for the rest of the run.
- A label `L` reads its whole cell, `L := v` writes it, `↑L` is its cell
  number. A label takes no subscript; it can be one, like a scalar.
- A vector whose head is assigned `↑L` reads the block through its own
  element width, like any other memory.
- Reaching a data block during execution is `R_DATA_EXECUTED`. A program
  jumps over its tables.
- `--dump` does not accept a data label.
- In a needed file the rules are the same, private `ь` labels included. A
  public data label can be used by the file it is in and by the files loaded
  after it; a file loaded earlier that uses the same name as a value clashes
  with it (`E_DUP_NAME`, `docs/program-header.md`, "Names shared between
  files").
- A table whose label nothing reads is data all the same, so a library may
  offer a table that not every program uses. The cost: a mistyped command
  made of numbers only, under a label nothing jumps to, is silently data and
  fails only when reached (`R_DATA_EXECUTED`).

## What a ФЭСМ backend must provide

A backend for ФЭСМ-4 runs the IR of `docs/ir.md` and gives the results and
failures of this document. It must provide:

- Word memory addressed from 1, with `static_cells` cells present at start,
  then the `ndata` cells of `data` (stored texts, data words, cells of
  addressed constants), defined
  and writable, and a growable heap above them,
  limited by `--memory`.
- Per-bit definedness, or an equivalent that gives the same `R_UNINIT` results.
- The operand locating order and the failure codes of `docs/ir.md`.
- The return stack with procedure identity per frame and the abandoning rule
  (`docs/ir.md`, "Abandoning a call").
- The eight machine commands, `cmd OP A B -> D`, exactly as [Machine
  commands](#machine-commands) gives them: `A` the first field, `B` the
  channel or the mode, `D` the result. That includes the 64 channels with 0,
  1 and 2 standing for the standard streams, the transmission of channels 1
  and 2 at a line break and of channel 1 before a read of channel 0 when that is a terminal, the run option that
  chooses between U+FFFD and 1 114 113 for input that is not a character,
  and the closing of opened files at the end of the run. A `cmd` with any
  other operation code is malformed IR.
- Lookup of a `--dump` name in `syms`, printing the cell as `NAME=decimal`, or
  `NAME=<undefined>` if no bit of it was written, after everything printed.
- Failure reports at the instruction's `loc`.

The backend interface is `Backend` in `src/backend.h`: a name, the machine
and version it implements (`ФЭСМ`, 4), and a `run` function taking the
`IrProgram`, the run options and an output stream. A backend is registered in
the table in `src/backend.c`; `backend_find` looks it up by machine and name.
