# Machines

**Status: 0.1, implemented.** This document defines what a machine
is and how backends relate to machines. Where it describes the present
translator it says so. "LS" and "PE" are the upstream
documents named in `docs/upstream.md`.

## What a machine is

The 1972 manual describes one reference language and several *concrete
representations*, one per computer (LS §2.1). The language deliberately leaves
open what only a computer can settle: how wide a word is, how far arithmetic
reaches, how many characters of a name count, what the machine commands are.

A **machine** is one complete set of answers. It is what PE calls an
*execution profile*, and what a program selects in its header:

```
машина ФЭСМ;
```

A machine may be a real historical computer (`М220`, `БЭСМ6`, `Минск22`) or
one defined here. Ours is **ФЭСМ**, фиктивная электронная счётная машина, the
"fictitious electronic computing machine", named after БЭСМ. It has a name
and a whole-number version, written `ФЭСМ-4` (`docs/program-header.md`).

The translator knows the machines by these names and versions: `ФЭСМ-4`,
`М220-1`, `БЭСМ6-1`, `Минск22-1`. Earlier versions of the
translator, and the documents written before this one, called them
`portable-45`, `m220`, `besm6` and `minsk22`, with versions such as `@0.1`.

A program is written for one machine. It is portable to another only if its
meaning does not depend on anything the two machines answer differently
(LS §2.1).

## The parts of a machine

| Part | Answers | Present state |
|---|---|---|
| **Rules** | Word size; arithmetic range; how many characters of a name are significant; which language forms are restricted | One row per machine in `src/machine.c` |
| **Command set** | Which raw machine commands (LS §7.11) exist and what they do | None, opaque or defined, in the machine's row in `src/machine.c`; `ФЭСМ-4` defines eight commands |
| **Memory representation** | How cells are addressed; how syllables and vector elements are packed into words | The same for every machine, fixed in the translator |
| **Execution policy** | What happens in every case the language leaves undefined: overflow, a negative result, an uninitialised read, a bad address, exhausted memory | Fixed in the VM; documented in `docs/fesm.md` |
| **Program representation** | Whether the program itself is in the machine's memory | *Outside memory* on `ФЭСМ-4`; *in memory* on the historical machines |

A machine's document states all five. `docs/fesm.md` is that document
for ФЭСМ.

### Rules

| | Word bits | Arithmetic bits | Significant characters |
|---|---|---|---|
| `ФЭСМ` | 45 | 36 | whole name |
| `М220` | 45 | 36 | 5 |
| `БЭСМ6` | 48 | 40 | 6 |
| `Минск22` | 36 | 36 | 6 |

The rules of a historical machine describe the EPSILON translator that
existed for it, not the hardware. They are kept for history and follow the
best evidence we have; they change in place, with no new version. What a
translator of the time merely had not implemented yet (vectors of words on
the M-220 and BESM-6, subscript sums on the M-220) is not kept as a rule.

### Command set

A machine's command set is in one of three states.

| State | Meaning | Machines |
|---|---|---|
| **None** | Any machine command is an error | none at present; `ФЭСМ-1` was |
| **Opaque** | Any command with balanced parentheses is accepted and preserved. Nothing else about it is checked, its meaning is not defined here, and it cannot be executed | `М220`, `БЭСМ6`, `Минск22` |
| **Defined** | A list of commands, each fully specified; any other command is an error | `ФЭСМ-4` |

In a defined set, each command is specified by:

- **Form.** The operation code and the fields, in order. For each field: what
  may be written there (a number, a value name, a vector element, …) and
  whether it is an **input**, read before the command acts, or an **output**,
  written when it completes. For machines defined in this project the form is
  fixed; see [The four-field form](#the-four-field-form).
- **Meaning.** What the command does, including the order of its effects.
- **Results.** What each output field receives. A command that can fail for
  reasons outside the program's control (a device error, for example) reports
  that through an output field, so the program can react.
- **Failures.** The cases that end the program, each with a named runtime
  code. These are misuses of the command, such as an operand outside its
  domain, not conditions of the outside world.

Rules that hold for every defined set on a machine defined in this project:

- **Any program may use them.** A command of the selected machine can be
  written anywhere a statement can, in user programs and library source
  alike. There is no privileged code.
- **A command is not data.** A label on a command is a jump target only.
  This follows from the machine's [program representation](#program-representation).
- **Adding, removing or changing a command makes a new version of the
  machine.**

A command outside the selected machine's set is `M_COMMAND`.

An opaque set checks no shape, not even the four-field M-220 form that
LS §7.11 documents. This is deliberate and low priority. It is to be revisited
when a historical machine gets a real backend, for example one producing
binaries for a BESM-6 emulator: that machine's command set then becomes a
defined one.

#### The four-field form

Every command of a machine defined in this project has the M-220 shape
(LS §7.11):

```
(op, a1, a2, a3)
```

| Field | Role |
|---|---|
| `op` | The operation code, octal as on the M-220 unless written with a prefix |
| `a1`, `a2` | Inputs. Read in this order before the command acts |
| `a3` | Output. Written when the command completes |

- A command's specification says which fields it uses. A used input may be
  anything that can stand as an operand on the right of an assignment; a used
  output may be anything that can stand on the left of one.
- **An unused field is written `0`.** Anything else there is an error.
- A command that needs more than two inputs or more than one result passes
  the rest through memory: a field holds the address of the cells.

The shape is "two operands and a place for the result", which is also the
shape of the IR's instructions, so a command needs no variable-length field
list anywhere in the translator.

### Memory representation

Today every machine uses the representation built into the translator:

- memory is an array of words addressed by cell number, from 1;
- syllables and packed vector elements are laid out from the high end of the word;
- a vector head holds the cell number of the vector's first cell.

Whether this becomes a per-machine choice is an
[open question](#open-questions).

### Program representation

Where the program lives is a property of a machine.

| | Meaning | Machines |
|---|---|---|
| **Outside memory** | The program is not in the machine's memory and cannot be read or changed. A parenthesised word is a command, executed and never data, or a data word, stored in memory and never executed | `ФЭСМ-4` |
| **In memory** | The program occupies memory words. A label on a parenthesised word names that word, which the program may read, change and then execute (LS §7.11; KR72 p. 37, `Ма := Ма + a`) | `М220`, `БЭСМ6`, `Минск22` |

The historical machines are check-only, so for them this records only what
their rules accept: a command's label may be used as data.

`ФЭСМ-4` keeps constant tables as data words (`docs/fesm.md`, "Data words").
Building or changing a command and then executing it was part of how
EPSILON was used. A machine whose whole program is in memory and can modify
itself is planned as a separate machine; `ФЭСМ` will not become one.

### Execution policy

The language leaves many cases undefined. A machine's policy says what
happens in each.

ФЭСМ's policy is that nothing is undefined: every such case is a
named runtime failure, and nothing is truncated, wrapped or zero-filled. A
historical machine's policy would be whatever the hardware did. A machine
bound to a host operating system could not promise as much as ФЭСМ
does.

## Backends

A **backend** executes or translates programs for one machine.

- **Each backend implements exactly one machine**, including its command set,
  memory representation and execution policy. A backend names its machine and
  version.
- **A machine may have several backends.** ФЭСМ has the VM today; a
  JavaScript or LLVM backend for ФЭСМ would implement the same
  machine and must give the same results and the same failures.
- **A machine with no backend is check-only.** Programs for it can be
  translated and checked but not run. `М220`, `БЭСМ6` and `Минск22` are in
  this state. There is no separate "runnable" property of a machine.
- **`--backend NAME`** chooses among the backends of the selected machine. A
  backend for another machine is an error. Without the option, the machine's
  default backend is used.

Running a program for a machine with no backend is `M_NO_BACKEND`.

## The IR

The IR (`docs/ir.md`) stays one representation shared by all machines. It
expresses the language: cells, syllables, vector elements, assignments, branches,
closed calls.

**Machine commands pass through the IR generically.** There is one
instruction for them. It carries the command's operation code and its fields,
inputs and outputs alike, and it has no meaning in the IR itself: the
machine's backends give it one. The IR therefore does not change when a
machine gains a command.

The listing form for the command `(1, x, 1, r)`, with `x` in cell 1 and `r`
in cell 2 (the program is in `docs/ir.md`):

```
0001 cmd 1 @1 #0 -> @2
```

Two consequences:

- **The IR document is no longer the whole contract for a backend.** A backend
  author reads the IR document for the language-level instructions and the
  machine's document for the command set and the execution policy. The ФЭСМ
  contract is "What a ФЭСМ backend must provide" in `docs/fesm.md`.
- **The IR is shared only among machines with the same memory
  representation.** Lowering computes syllable shifts and element positions, so
  the representation is already built into the instructions' operands.

## Machines today

| Machine | Command set | Backends | Status |
|---|---|---|---|
| `ФЭСМ-4` | defined: eight commands | `vm` | Implemented; the default |
| `М220-1` | opaque | none | Check-only |
| `БЭСМ6-1` | opaque | none | Check-only |
| `Минск22-1` | opaque | none | Check-only |

### `ФЭСМ-4`

`ФЭСМ-1` with a defined command set of eight commands: the printer, added
in version 2, the reader, added in version 3, and in version 4 the byte
printer and byte reader, channels, and the commands for files. Each version
replaced the one before: the translator provides one version of each machine
and keeps no earlier ones at this stage.

| Command | Meaning |
|---|---|
| `(1, x, k, r)` | Sends the character with code point `x` to channel `k`, as UTF-8 |
| `(2, 0, k, r)` | Takes the next character from channel `k`, decoded from UTF-8 |
| `(3, x, k, r)` | Sends the byte `x`, 0 … 255, to channel `k` |
| `(4, 0, k, r)` | Takes the next byte from channel `k` |
| `(5, p, m, r)` | Opens the file named by the stored text at `p` in mode `m`; `r` is its channel |
| `(6, 0, k, r)` | Closes channel `k` |
| `(7, n, k, r)` | Moves channel `k` to byte `n` from the start |
| `(0o10, 0, k, r)` | Tells where channel `k` is |

Channel 0 is standard input, 1 standard output, 2 standard error.
Their results, their failures, the modes and the handling of input that is
not a character are specified in `docs/fesm.md`, "Machine commands".

On the standard channels the printer works by lines:

- Characters collect in the printer. Sending a line break (code point 10)
  transmits the line.
- A failure to transmit is therefore learned, at the latest, by the command
  that sends the line break; that command's `r` is 1.
- Once the printer has failed it stays failed: every later command gives
  `r` = 1.
- The printer may transmit earlier than the line break, for instance when a
  line is very long. A failure is then reported by the command during which
  it was learned.
- Characters still in the printer when the program ends are transmitted then.
- The behaviour is the same whether the output goes to a terminal, a file or
  a pipe.

The four data commands are the only way anything leaves or enters the machine.
Katun (`docs/katun.md`) and ВводВывод (`docs/vvodvyvod.md`) are written in
EPSILON on top of them. The readers report the outside world and never end
the program.

Before it waits for input from a terminal, the printer transmits what it
holds, so that a prompt without a line break is seen. When the input is a
file or a pipe nobody is waiting for a prompt, and nothing is transmitted
on that account: a program that copies its input to its output would
otherwise send every character separately. What is printed is the same in
both cases; only when it leaves differs.

The second field of every command selects a channel, which is how files came in without changing the form of a command.

### The historical machines: check only

The machines `М220`, `БЭСМ6` and `Минск22` (`--machine М220`, or `машина М220;`
in the header) enforce the static restrictions below and the core-language
checks with their own word size (which bounds number literals, constants, code
patterns, syllable widths and shift counts). They do not execute: `run` and `ir`
fail with `M_NO_BACKEND`, exit 1, and `--print-config` reports
`backend: (none)`. No historical instruction set, I/O or memory layout is
emulated.

The historical machines do not enforce their source alphabets: every machine
reads source as `docs/source-text.md` describes. For example `Минск22` accepts
Cyrillic names although LS §2.1 lists uppercase Latin letters only for it.

| Machine | Word / arithmetic bits | Significant name length | Raw machine commands |
|---|---|---|---|
| `М220-1` | 45 / 36 | first 5 code points | accepted; their labels may be used as data |
| `БЭСМ6-1` | 48 / 40 | first 6 code points | accepted; their labels may be used as data |
| `Минск22-1` | 36 / 36 | first 6 code points | accepted; their labels may be used as data |

These rules describe each machine's EPSILON translator of the time, not its
hardware. Vectors of words and subscript sums are allowed on every machine.
The 1972 manual lacks vectors of words on the M-220 and BESM-6 and subscript
sums on the M-220 (KR72 p. 13); those translators had not implemented them
yet, and the authors' own M-220 programs in [PR74] use both. The manual
also requires a formal on the M-220 to be a scalar not used before (KR72
pp. 26, 30); the M-220 translator's own text gives two procedures the formal
`s1` ([SYS72] pp. 70–71), so that rule is not applied either. The machines
now differ in word size, arithmetic range and name length only.

Reading or assigning any other label is `M_LABEL_AS_DATA` on every machine.
On these three machines the program is in memory, so `↑` gives the address
of any label, as the EPSILON-M translator takes the end of its own text with
`КТХ: ;` and `↑ КТХ` ([SYS72] p. 63). On `ФЭСМ` only a label on a data word
has an address.

## A stress test: a `linux` machine

Not planned. It was used to test whether this model holds: a machine whose
single command performs any Linux system call, given the call number and its
arguments.

| Aspect | Outcome |
|---|---|
| Selecting it in the header | Fits: `машина Линукс;` |
| One command with machine-defined fields | Fits (LS §7.11) |
| One generic IR instruction | Fits |
| Results | Requires output fields. Now part of the model |
| Memory | Does not fit. A system call takes host addresses of bytes; cell numbers and high-end packing mean nothing to the host. The machine would need its own memory representation |
| Execution policy | Cannot match ФЭСМ. The host writes memory and returns values the translator cannot predict. The machine would have its own, weaker policy |
| Backend | Would not be the VM. A native backend is the natural one, which is why a backend belongs to one machine |

## What this changes

All of it is implemented:

- `src/machine.c`: the `machine_commands` flag became a command set (none,
  opaque, or a table); the `executable` flag is gone.
- `src/backend.[ch]`: a backend records its machine and version; lookup is by
  machine and name.
- `src/ir.h`, `src/lower.c`, `src/vm.c`: one machine-command instruction,
  `cmd`, with input and output operands.
- `docs/ir.md`: has that instruction; the backend contract has left it.
- `docs/fesm.md`: has "Machine commands" and the backend contract.
- PE says "profile"; this document says "machine". They are the same thing.
  The command-line option is `--machine`, formerly `--profile`.

## Open questions

1. **Memory representation per machine.** Should addressing and packing be
   part of a machine's definition, with the IR and lowering parameterised by
   them? Not needed until a second machine with a backend exists.
