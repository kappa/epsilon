# Katun: the output library

**Status: 0.2 of `Катунь-1`, implemented.**

Katun (Катунь, after the river in the Altai) is a library for printing text
and numbers. A program selects it in its header:

```
описание "сумма чисел от 1 до 10";
нужно Катунь, строки;
начало
    i:=0; s:=0;
М1: i:=i+1; s:=s+i;
    i<10? да М1;
    ТЕКСТ("сумма = "); ЧИСЛО(0, 0, s); СТРОКА;
    стоп
конец*
```

```
сумма = 55
```

Katun is written in EPSILON. Its source is the file `lib/Катунь.eps` of the
source tree, for anyone to read or change. That directory is the default
library directory of a build, so `нужно Катунь;` finds it with no option.

This document is the contract between Katun and the programs that use it. How
the translator finds and loads a library is described in
`docs/program-header.md`.

## Historical basis

The 1972 manual describes a «Катунь» processor for the M-220
(`EPSILON-Katun-1972-Translation.md`, pp. 53–56 of the manual). This library
is a **reconstruction inspired by it**, not a reproduction.

| From the manual | Ours |
|---|---|
| The names `ТЕКСТ`, `ЧИСЛО`, `СТРОКА`, `РАЗМЕТКА`, `КАНАЛ` | The meaning of every parameter the manual leaves unstated |
| `ТЕКСТ` takes a string or stored text | How text is stored; strings as a separate extension, `строки` |
| `ЧИСЛО` has three parameters: storage form, output format, the number | The values of the first two |
| `РАЗМЕТКА` has six numeric parameters | `КАНАЛ` having one, a channel number |
| Output accumulates in a vector `КЛ` and is printed by `СТРОКА` | The size of `КЛ` |
| Scalars beginning `СВ` connect the standard procedures | A single status scalar `СВ` and its values |
| The library is written in EPSILON | |

The preprocessor of the original, which rewrote programs before translation,
is not reconstructed. In particular, the original's strings as actual
parameters were part of its preprocessing; here they are a language extension
of their own, `строки` (`docs/strings.md`), which a program selects
separately.

## Requirements

| | |
|---|---|
| Feature id | `Катунь-1`, a library |
| Machine | Any that ВводВывод runs on; today `ФЭСМ-4` |
| Other features | `ВводВывод` (`docs/vvodvyvod.md`), loaded for it. A program that wants to write `ТЕКСТ("…")` selects `строки` itself |

Its header:

```
библиотека Катунь-1;
описание "Катунь: печать текста и чисел";
нужно ВводВывод;
```

Katun is written in EPSILON and uses no machine command. It reaches the
outside world only through `ВЫВОД СИМВОЛА` of ВводВывод, so a program that
needs Katun has ВводВывод's names as well.

## The line

Katun holds one line of output at a time, the **line**. `ТЕКСТ` and `ЧИСЛО`
append characters to it; `СТРОКА` prints it and empties it. Nothing is printed
until `СТРОКА` is called.

The line holds at most **256 characters**. A character is one Unicode code
point.

**A call that does not fit appends nothing.** If the characters a call would
add exceed the room left in the line, the line is unchanged and `СВ` is 1.

## Status: `СВ`

Every Katun procedure sets the scalar `СВ` before it returns.

| `СВ` | Meaning |
|---|---|
| 0 | Done |
| 1 | The line is full; nothing was appended |
| 2 | The printer failed |
| 3 | A bad argument, or a line holding a value that is not a character |
| 4 | The procedure is not defined in this version |

A program may test `СВ` after any call and may ignore it. Katun never ends the
program by itself.

Katun's own statements run before the program's first statement, so the line
is empty and `СВ` is 0 before the first call.

## Procedures

### `ТЕКСТ(т)`

Appends a text to the line.

`т` is the address of a stored text (see [Texts](#texts)): `ТЕКСТ(T)`, or,
in a program that has selected `строки`, a string, `ТЕКСТ("сумма = ")`.

Sets `СВ` to 0, or to 1 if the text does not fit. The length is compared
with the room left before any character is read, so a text whose length cell
is larger than 256 gives 1 and nothing else is read.

### `ЧИСЛО(вид, формат, x)`

Appends the number `x` to the line in decimal, with a decimal point if
`вид` asks for one.

| Parameter | Meaning in version 1 |
|---|---|
| `вид` | How `x` is stored: how many of its last decimal digits are a fraction. 0 is a whole number. 2 is a number kept in hundredths, so 438 is printed `4.38`. From 0 to 11; above that, reserved |
| `формат` | The minimum width in characters, the point included. A shorter number is preceded by spaces. 0 means no padding. A longer number is printed in full |
| `x` | The number, from 0 to 2³⁶-1 = 68719476735 |

Sets `СВ` to 0; to 1 if the padded number does not fit; to 3 if `вид` is
above 11 or `x` is above 2³⁶-1. The arguments are checked first: a bad argument gives
3 even when the line is full. A width of any size is accepted; one above 256
never fits.

`ЧИСЛО(0, 0, 55)` appends `55`. `ЧИСЛО(0, 6, 55)` appends four spaces and `55`.

**A fraction.** The language has whole numbers only, so a program that
needs a fraction keeps the number in tenths, hundredths and so on, and
`вид` says which. There is always a digit before the point and exactly
`вид` digits after it: `ЧИСЛО(2, 0, 438)` appends `4.38`, `ЧИСЛО(2, 0, 7)`
`0.07`, `ЧИСЛО(1, 0, 120)` `12.0`. Nothing is rounded: the program rounds
before it prints.

Sign position and the insertion of spaces within a number, which the manual
mentions, are not in this version.

### `СТРОКА`

Prints the line: sends each of its characters to the printer in order, then a
line break (code point 10), then empties the line. An empty line prints as a
blank line.

Sets `СВ` to 0; to 2 if the printer reported a failure; to 3 if the line
holds a value that is not a character, which a program can put there
through a stored text of its own making. The printer transmits a line when
it receives the line break (`docs/fesm.md`), so a failure is normally
learned at that point. In both cases the characters before the stop are
sent, the rest and the line break are not, and the line is emptied.

A line that is not printed when the program reaches `стоп` is lost.

### `ЖУРНАЛ`

Ends the line as `СТРОКА` does, but sends it to standard error, channel 2,
whatever channel is selected, and leaves that selection as it was. It is
for messages about the run, as `clog` is in C++. `СВ` as for `СТРОКА`.

```
ТЕКСТ("строка "); ЧИСЛО(0, 0, n); ТЕКСТ(": не разобрана"); ЖУРНАЛ;
```

The manual has no such procedure; it is ours.

### `РАЗМЕТКА(a, b, c, d, e, f)` — not yet defined

Reserved for the layout of a document: in the manual, the widths of the left
margin, centre and right margin and the heights of the top margin, centre and
bottom margin.

**In version 1 this procedure does nothing and sets `СВ` to 4.** It will be defined
in a later version of Katun. A program should not rely on its doing nothing.

### `КАНАЛ(k)`

Chooses where `СТРОКА` prints: channel `k` of ВводВывод
(`docs/vvodvyvod.md`, "Files"). 1 is standard output, 2 standard error, and
a file opened with `ФАЙЛ` has its own number.

Sets `СВ` to 0. It is the same as `КАНАЛ ВЫВОДА(k)`: the choice holds for
everything printed afterwards, by Katun or through ВводВывод directly, until
it is changed or the channel is closed. The line being built is not
affected; it goes wherever the channel points when `СТРОКА` is called.

The manual names `КАНАЛ` among Katun's procedures and does not state its
parameters; one channel number is ours.

## Texts

A stored text occupies consecutive cells:

| Cell | Holds |
|---|---|
| first | the length *n*, in characters |
| next *n* | one character each, as a Unicode code point |

`ТЕКСТ` takes the address of the first cell. A program can build a text in a
vector of full words and pass the vector's head:

```
список T[4×45]; T[1]:=3; T[2]:=1076; T[3]:=1072; T[4]:=33;
ТЕКСТ(T); СТРОКА
```

prints `да!`.

### Strings

With the `строки` extension a program can write a text directly:
`ТЕКСТ("сумма = ")`. A string is an operand whose value is the address of a
stored text in exactly the format above (`docs/strings.md`), so `ТЕКСТ`
cannot tell the two apart.

Katun does not select `строки` and does not depend on it. A program that
prints only numbers, or texts it has stored itself, needs only
`нужно Катунь;`.

## Failures

Katun reports through `СВ`, but it is ordinary EPSILON running on the machine,
and the machine's own failures still apply. In particular:

- `ТЕКСТ(T)` with an address that is not a readable text fails as any bad
  memory access does (`R_BAD_ADDRESS`, `R_UNINIT`).

Such a failure is reported at the place in `Катунь.eps` where it happened,
with the path at which the file was found:

```
$ ./build/epsilon run --library-path lib bad.eps
lib/Катунь.eps:11:30: runtime failure[R_BAD_ADDRESS]: address 0 is outside memory 1…281
```

for a program `bad.eps` that calls `ТЕКСТ(0)`.

Translated and run on its own, `Катунь.eps` passes `check` and fails `run`
with `R_FELL_OFF_END`, as a file meant to be needed does
(`docs/program-header.md`).

## Names

Selecting Katun takes these names in the program's single global namespace:

| Names | Use |
|---|---|
| `ТЕКСТ`, `ЧИСЛО`, `СТРОКА`, `ЖУРНАЛ`, `РАЗМЕТКА`, `КАНАЛ` | The procedures |
| `СВ` | The status scalar. A program reads it |
| `КЛ` | The line. A program must not use it |
| names beginning `ь` | Katun's internals. Private to `Катунь.eps`: they cannot clash with a program's names, even its own `ь` names (`docs/program-header.md`) |

A program that declares any of the first eight again, as a word, vector,
label or procedure, or uses a procedure as a scalar or a value, gets
`E_DUP_NAME` at its own line, citing the name's place in `Катунь.eps`
(`docs/program-header.md`, "Names shared between files"). Reading `СВ`, or
assigning it, is not a declaration: it is the same scalar.

## Output

The printer is the standard output of the translator, and characters are
written as UTF-8. Values printed by `--dump` appear after all program output.

## Not in version 1

- `РАЗМЕТКА` (reserved, see above).
- The "number of copies" of `СТРОКА`.
- Sign position and spacing in `ЧИСЛО`; numbers above 2³⁶-1.
- Any input. Katun prints. Input is ВводВывод (`docs/vvodvyvod.md`).
