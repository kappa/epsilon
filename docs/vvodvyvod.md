# ВводВывод: the `input` and `output` library

**Status: 0.1 of `ВводВывод-1`, implemented.**

ВводВывод ("input-output") moves memory cells between a program and the
outside world. A program selects it in its header:

```
нужно ВводВывод;
начало
    список A[3×45], B[3×45];
    input(A, 3);
    B[1]:=A[3]; B[2]:=A[2]; B[3]:=A[1];
    output(B, 3);
    стоп
конец*
```

Given three lines on standard input it prints them in reverse order:

```
000000000000001          000000000000003
123456701234567    →     123456701234567
000000000000003          000000000000001
```

The library is written in EPSILON. Its source is `lib/ВводВывод.eps`, in the
default library directory of a build, so `нужно ВводВывод;` finds it with no
option. This document is the contract between the library and the programs
that use it.

## Historical basis

Pottosin and Rar call `input` and `output` standard EPSILON procedures
(PR74 p. 425). Their programs call them in two forms, and explain one
(LS §8, PE §5.1).

| From the paper | Ours |
|---|---|
| The names `input` and `output` | The library's name; no Russian names for the procedures are known, so there are none |
| `input(x, y)`, `output(x, y)`: a pointer to the first memory cell and the length of the information (p. 432) | The length is counted in cells |
| `input(program)`, `output(record)`: one argument, a vector (pp. 428–429) | **Not provided.** A procedure has one number of arguments, and a vector head does not carry the vector's length. An extract from the paper adds the length |
| Nothing on the medium, the coding, the end of input or errors | The format, the status scalar and everything else below |

The paper's two programs run with these procedures, each call given its
length (`docs/esel.md`). The compiler's `input(program)` expects the program
already coded as cells.

## Requirements

| | |
|---|---|
| Feature id | `ВводВывод-1`, a library |
| Machine | `ФЭСМ-3`, for its printer `(1, x, 0, r)` and reader `(2, 0, 0, r)` (`docs/machines.md`) |
| Other features | None |

## The format

A cell travels as one line: **exactly 15 octal digits, most significant
first, then a line break** (code point 10). 15 octal digits are the 45 bits
of a cell. There are no spaces, no sign and no shorter form.

Cells go to standard output and come from standard input, the only streams
ФЭСМ has. A program that also prints text mixes it with its cells.

## Status: `СВВ`

Both procedures set the scalar `СВВ` (состояние ввода-вывода) before they
return. It begins with `СВ`, as the scalars that connect a program to the
standard procedures do in the 1972 manual.

| `СВВ` | Meaning |
|---|---|
| 0 | Done |
| 1 | `input`: the input ended where a line would begin, before all the cells were read |
| 2 | `input`: a line that is not 15 octal digits and a line break |
| 3 | `output`: the printer failed. `input`: the input device failed |

A program may test `СВВ` after a call and may ignore it. Neither procedure
ends the program for a condition of the outside world. `СВВ` is 0 before the
first call.

## The procedures

### `output(p, n)`

Writes the cells `p` … `p+n−1`, each as one line.

- `p` is an address. A vector's bare name is the address of its first cell:
  `output(record, n)`.
- `n` = 0 writes nothing and sets `СВВ` to 0.
- Every bit of a cell must have been assigned. A cell never assigned, or a
  packed vector with an element never assigned, fails as any such read does
  (`R_UNINIT`); the lines before it are already written, and so are the
  digits of that cell before the unassigned part, without a line break. A
  program passes the filled length or clears its vector first.
- A bad address ends the program as any such access does
  (`R_BAD_ADDRESS`), with the location inside the library.
- If the printer reports a failure, the procedure stops and sets `СВВ` to 3.

### `input(p, n)`

Reads `n` lines into the cells `p` … `p+n−1`.

- A cell is written only after its whole line has been read and found
  correct, and it is written whole, so all its bits are defined.
- At the first line that cannot be read the procedure stops. Cells already
  read keep their new values; the others are untouched.
- The end of input where a line would begin gives 1. Anything else that is
  not a correct line gives 2: fewer or more than 15 digits, a character that
  is not an octal digit, a last line without its line break. A line ending
  in CR LF is such a line: the format has a bare line break.
- After a 2 the reader stands just past the character that was wrong; the
  rest of the line is not skipped. After a line that was too short, that
  character is its line break, so the next call starts on the next line.
- A bad address ends the program (`R_BAD_ADDRESS`), after the line has been
  read.
- `n` = 0 reads nothing and sets `СВВ` to 0.

A packed vector is filled cell by cell: for `список A[5×9]`, the line
`001002003004005` gives `A[1]` = 1 … `A[5]` = 5.

## Names

| Name | Kind |
|---|---|
| `input`, `output` | Closed procedures |
| `СВВ` | Scalar |

Every other name in the library begins with `ь` and is private to it
(`docs/program-header.md`, "Private names").

## What ВводВывод does not do

- The one-argument forms of the paper.
- Channels or files. If they come, they come as a selecting procedure in a
  later version, in the manner of Katun's `КАНАЛ`, and through the spare
  field of each machine command. `input` and `output` keep two arguments.
- Text: reading a line of characters or a number. The reader command
  `(2, 0, 0, r)` is enough to write that in EPSILON.
- The procedures of the 1972 manual's listing 22 (`ввод`, `текст`, `лента`).
