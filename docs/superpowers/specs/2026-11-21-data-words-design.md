# Data words on ФЭСМ: design

**Status: proposed, 2026-11-21.**

## Intent

Both historical code collections keep constant tables in the program text as
parenthesised machine words under a label, and reach them through the label
(KR72 pp. 56–61, listing 22; PR74 p. 426, the ESEL compiler). EPSILON has no
other way to give a vector initial contents. `ФЭСМ` rejects this today
(`M_LABEL_AS_DATA`), so those programs cannot run on the only machine that
runs anything. After this change they can.

## Decisions already made (Alex, 2026-11-21)

- `ФЭСМ` supports labelled data words.
- **A bare label reads the word; `↑` gives its address** (KR72 pp. 16–17,
  36–37). The ESEL compiler's `oper := opertable` lacks the `↑`; that is a
  misprint, fixed in our extract.
- **Where the program lives is a property of a machine.** On `ФЭСМ-2` the
  program is not in memory and cannot be modified. A future machine will keep
  its whole program in memory, self-modifiable, for the KR72 p. 37 case
  (`Ма := Ма + a`, then executing `Ма`). That machine is a separate feature.

## Goals

- A program for `ФЭСМ` can declare words of constant data in its text, read
  and write them through their label, and take their address with `↑`.
- The two historical idioms work as printed, after only the adaptations
  already agreed for extracts (misprints, Russian keywords).

## Non-goals

- Executing a word that the program built or changed. That is the future
  machine.
- Names inside a data word (`(50, x, 0, 0)` as data). Neither collection
  needs it.
- Any change to `М220`, `БЭСМ6`, `Минск22`. They stay check-only, accept any
  parenthesised text, and allow a command's label as data.

## Anti-goal

Nothing here may have to be taken back when the in-memory machine arrives.
In particular no meaning is given on `ФЭСМ` to a label that is both jumped to
and used as data: that stays an error.

## Approaches

| | How a data word is told from a command | Verdict |
|---|---|---|
| **A. By use** | A label used as data makes the words from it onward data | **Chosen** |
| B. By form | Any word that is not a command of the machine is data | Rejected: `(1, 65, 0, 0)` in a table would print; a command added later would silently turn data into code |
| C. Everything in memory | Every parenthesised word is an encoded cell, commands too | Rejected for `ФЭСМ-2`: it is the future machine |

## Design

### The machine property

`docs/machines.md` gains a fifth part of a machine, **program
representation**: *outside memory* or *in memory*.

- `ФЭСМ-2`: outside memory. Commands are not data and cannot be changed.
  Data words are in memory.
- The historical machines: in memory, as they were. This only records what
  their rules already imply (a command's label may be used as data).

No field is added to the machine table in the code until a machine with a
backend differs.

### What is a data word

On `ФЭСМ`:

- A label is **used as data** when it appears anywhere a value name can: read,
  assigned, or under `↑`.
- A **data block** begins at a parenthesised-word statement whose label is
  used as data, or (added 2026-11-22) whose label is not a jump target and
  whose fields are all numbers, so that a table nothing reads is still data.
  It runs through the parenthesised-word statements that
  follow it immediately, labelled or not. It ends at the first statement of
  any other kind.
- Every word of a data block is data. Every other parenthesised word is a
  command, checked as today.
- A label inside a data block that is a jump target is `M_LABEL_AS_DATA`
  (message: on this machine a word is either data or a command).
- A label used as data that is not on a parenthesised word stays
  `M_LABEL_AS_DATA`.

### The value of a data word

All numbers in a data word are octal, as in both sources.

| Form | Value |
|---|---|
| `(n)` | `n`, at most 45 bits (15 octal digits) |
| `(op, a1, a2, a3)` | `op`·2³⁶ + `a1`·2²⁴ + `a2`·2¹² + `a3`; `op` at most 9 bits, each `a` at most 12, the M-220 layout |

Any other number of fields, a field that is not a number, a digit 8 or 9, or
a value too wide for its position is a translation error, with the existing
codes for a malformed command and for a number that does not fit.

### Storage and behaviour

- The words of a block occupy consecutive cells, in source order, in the
  area that already holds string texts (`IrProgram.data`). Blocks are laid
  out in source order.
- The cells are fully defined before the first instruction and are ordinary
  writable memory. Writing one changes it for the rest of the run.
- `L` as a value reads the whole cell; `L := v` writes it; `↑L` is its cell
  number. A label takes no subscript.
- A vector head assigned `↑L` reads the block through the vector's own
  element width, as any aliased memory.
- **Reaching a data block during execution is a runtime failure**, new code
  `R_DATA_EXECUTED`. A program jumps over its tables, as the ESEL compiler
  does with `goto start`.
- In a needed file the rules are the same; the label follows the usual name
  rules, `ь` names included.

### Version

`ФЭСМ` stays version 2. No command is added or changed, and every program
that translated before still means the same. *(My call; say if you want
`ФЭСМ-3`.)*

### What changes

- `src/parser.c`: on a machine with a defined command set, a parenthesised
  statement of one field parses; which fields are legal is decided after
  label use is known.
- `src/sema.c`: finds data blocks; applies the rules above.
- `src/lower.c`: places blocks in `IrProgram.data`; a data label is the
  operand for its cell; one trap at the start of each block.
- `src/diag.h`: `R_DATA_EXECUTED`.
- `docs/machines.md`, `docs/fesm.md`, `docs/ir.md`, `docs/upstream.md` (PE
  marks program-resident data as undecided; we decide it), `AGENTS.md`.
- Tests: unit tests per rule; corpus programs in `kr72/` and a new group for
  PR74 extracts: the listing 22 message table read through `сигнал`, and the
  ESEL operator tables read and modified through `oper` and `prior`.

## Left to the builder

- Whether `--dump` accepts a data label.
- How the IR listing shows the data area.
- The AST shape for a parenthesised statement whose kind is not yet known.
