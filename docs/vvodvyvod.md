# ВводВывод: input and output

**Status: `ВводВывод-1`, implemented.**

ВводВывод ("input-output") is how a program takes anything in and sends
anything out. The machine gives it two kinds of input and output, and the
feature has a layer for each, as Perl has `readline` and `print` beside
`sysread` and `syswrite`:

| Layer | Unit | Input | Output | In Perl |
|---|---|---|---|---|
| Text | a character | `ВВОД СИМВОЛА(x)` | `ВЫВОД СИМВОЛА(x)` | `getc`, `print` |
| Text | a line | `ВВОД СТРОКИ(p, m)` | `ВЫВОД СТРОКИ(p)` | `readline`, `print` |
| Raw | bytes | `ВВОД(v, n)`, `input (v, n)` | `ВЫВОД(v, n)`, `output (v, n)` | `sysread`, `syswrite` |

A program selects it in its header:

```
нужно ВводВывод;
начало
    список С[81×45];
Ц:  ВВОД СТРОКИ(С, 80);
    СВВ≠0? да К;
    ВЫВОД СТРОКИ(С); на Ц;
К:  стоп
конец*
```

This copies its standard input to its standard output, line by line.

- **A character is a Unicode code point.** In the text layer a program never
  sees bytes or an encoding: the machine decodes and encodes UTF-8.
- **A byte is 0 to 255.** In the raw layer nothing is decoded; a program
  sends and takes exactly the bytes its declarations describe.
- **A stream is text or it is bytes.** Using both layers on one stream is
  not promised to work.

What a cell, a machine word and a character are is in
`docs/cells-words-characters.md`.

## A feature in two parts

ВводВывод cannot be written in EPSILON alone. `ВВОД (v, n)` fills the vector
`v` element by element, and only the translator knows the element width a
vector was declared with; a procedure receives an address and nothing more.
So, as Read and Write were in Pascal, the raw layer is built into the
translator, and everything else is EPSILON (`docs/extending.md`):

| Part | Where | What |
|---|---|---|
| Built in | `src/construct.c` | `ВВОД`, `ВЫВОД` and their English spellings `input`, `output` |
| Library | `lib/ВводВывод.eps` | `ВВОД СИМВОЛА`, `ВВОД СТРОКИ`, `ВЫВОД СИМВОЛА`, `ВЫВОД СТРОКИ`, `КОНЕЦ ВВОДА`, `СВВ`, `СЧВВ` |

`нужно ВводВывод;` gives both.

## Historical basis

Pottosin and Rar call `input` and `output` standard EPSILON procedures
(PR74 p. 425). Their programs call them in two forms, and explain one
(LS §8, PE §5.1).

| From the paper | Ours |
|---|---|
| The names `input` and `output` | Their Russian forms `ВВОД` and `ВЫВОД`, and the name of the feature |
| `input (program)` on `vector program [α × 9]`, `output (record)` (pp. 428–429): a vector, filled or sent element by element | The same, with the number of elements as a second argument: nothing in the language gives a vector's length |
| `input (x, y)`, `output (x, y)`: "a pointer to the first cell to be transput" and "the length of information to be transput" (p. 432) | The same: `y` cells from the address `x` |
| "The philosophy of EPSILON regards the internal representations of external objects as a programmer's private affair" (p. 418) | The declaration of the vector is the description of the external form: its widths decide the bytes |
| "The best approach should be the inclusion in the language of both a universal code mechanism and a fixed representation for a certain class of characters" (p. 419) | Both: bytes are the universal mechanism, Unicode characters the fixed representation |
| Nothing on the medium, the end of input or errors | The status and count scalars, and the text layer |

The authors' word for a character is `символ`; a machine of 1972 did not
read, it had input and output. Hence the names. The paper's two programs
run with these constructs, their declarations as printed (`docs/esel.md`).

## Requirements

| | |
|---|---|
| Feature id | `ВводВывод-1`, an extension with a library part |
| Machine | `ФЭСМ-4`, for its four commands: characters and bytes, each way (`docs/fesm.md`) |
| Other features | None |

## Status: `СВВ`

Every procedure and construct sets the scalar `СВВ` (состояние
ввода-вывода) before it is done. It begins with `СВ`, as the scalars that
connect a program to the standard procedures do in the 1972 manual.

| `СВВ` | Meaning | Set by |
|---|---|---|
| 0 | Done | all |
| 1 | The input has ended | input |
| 2 | Input that is not a character, when the machine reports it | `ВВОД СИМВОЛА`, `ВВОД СТРОКИ` |
| 3 | The device failed, on input or on output | all |
| 4 | The line is longer than the room given | `ВВОД СТРОКИ` |
| 5 | The bytes read hold a value wider than the element | `ВВОД` |
| 6 | A value that is not a character | `ВЫВОД СИМВОЛА`, `ВЫВОД СТРОКИ` |
| 7 | The input ended inside an element | `ВВОД` |

A program may test `СВВ` and may ignore it. Nothing here ends the program
for a condition of the outside world. `СВВ` is 0 before the first call.

## Count: `СЧВВ`

The scalar `СЧВВ` (счётчик ввода-вывода) says how much the last transfer of
more than one unit moved, whether it finished or stopped early.

| After | `СЧВВ` is |
|---|---|
| `ВВОД(v, n)`, `ВЫВОД(v, n)` | The elements transferred in full: elements of a vector, whole words of a vector of words, cells from an address. `n` when `СВВ` is 0 |
| `ВВОД СТРОКИ(p, m)` | The characters stored, the same as the length cell |
| `ВЫВОД СТРОКИ(p)` | The characters of the text sent, not counting the line break |

`ВВОД СИМВОЛА` and `ВЫВОД СИМВОЛА` do not change it. It is 0 before the
first call.

## Text: one character and one line

### `ВВОД СИМВОЛА(x)`

Puts the next character of standard input into `x`, and the outcome into
`СВВ`. An open procedure: `x` is anything that can be assigned, a scalar, a
vector element or a syllable.

| `x` after the call | `СВВ` | Meaning |
|---|---|---|
| 0 … 1 114 111 | 0 | The code point of a character |
| `КОНЕЦ ВВОДА` | 1 | The input has ended. Every later call gives the same |
| `КОНЕЦ ВВОДА` | 2 | Input that cannot be decoded as a character (see below) |
| `КОНЕЦ ВВОДА` | 3 | The input device failed. Every later call gives the same |

`КОНЕЦ ВВОДА` is the one value that is not a character, as `EOF` is in C. A
loop tests for it alone and looks at `СВВ` afterwards if the cause matters.

```
нужно ВводВывод;
начало
    n:=0;
Ц:  ВВОД СИМВОЛА(символ);
    символ=КОНЕЦ ВВОДА? да К;
    n:=n+1; на Ц;
К:  стоп
конец*
```

**Input that is not a character.** By default the machine gives the
replacement character U+FFFD for it, and the program is not told: `СВВ` is
0. Run with `--undecodable stop`, the machine reports it, and the library
turns it into `КОНЕЦ ВВОДА` with `СВВ` 2; unlike the true end, the next call
goes on after it (`docs/fesm.md`, "Machine commands").

### `ВВОД СТРОКИ(p, m)`

Reads one line of standard input and stores it from address `p` as a stored
text (`docs/strings.md`): the length in the first cell, then one character
per cell. `m` is the most characters it may store, so the room at `p` must
be `m` + 1 cells.

- **The line break** (code point 10) ends the line. It is taken from the
  input and not stored. A carriage return before it is stored like any
  other character.
- **The result is a text.** It can go straight to Katun's `ТЕКСТ`.

| `СВВ` | Length | Meaning |
|---|---|---|
| 0 | 0 … `m` | A line. Also a last line that the input ends without a line break |
| 1 | 0 | The input has ended: there is no line |
| 4 | `m` | The line is longer than `m`. The first `m` characters are stored; the rest of the line waits for the next call of `ВВОД СТРОКИ` or `ВВОД СИМВОЛА` |
| 2, 3 | what was read | Undecodable input or a device failure in the middle of a line, as for `ВВОД СИМВОЛА` |

The length cell is always written, so the text at `p` is valid whatever the
outcome. A line of exactly `m` characters is whole, `СВВ` 0.

```
нужно ВводВывод, Катунь;
начало
    список С[81×45];
Ц:  ВВОД СТРОКИ(С, 80);
    СВВ≠0? да К;
    ТЕКСТ(С); СТРОКА; на Ц;
К:  стоп
конец*
```

### `ВЫВОД СИМВОЛА(x)`

Sends the character `x` to standard output, as `putchar` does.

| `СВВ` | Meaning |
|---|---|
| 0 | Sent |
| 3 | The printer failed |
| 6 | `x` is not a character: above 1 114 111, or from 55 296 to 57 343. Nothing is sent |

A machine word can hold values that are no character, so this is checked
before the printer is asked; the program is never ended for it.

### `ВЫВОД СТРОКИ(p)`

Sends the stored text at address `p` and then a line break, as `puts` does.
A line taken by `ВВОД СТРОКИ` is written back unchanged by `ВЫВОД СТРОКИ`.

| `СВВ` | Meaning |
|---|---|
| 0 | Sent |
| 3 | The printer failed; the characters before the failure are sent |
| 6 | The text holds a value that is not a character. Output stops there: the characters before it are sent, and no line break |

The printer transmits when it receives a line break (`docs/fesm.md`), so
characters sent with `ВЫВОД СИМВОЛА` appear when the line is ended. Katun
keeps its own line until `СТРОКА`; a program that uses both sees each
library's output in the order the line breaks are sent.

## Raw: `ВВОД(v, n)` and `ВЫВОД(v, n)`

`ВВОД(v, n)` fills `n` elements of `v` from the bytes of standard input.
`ВЫВОД(v, n)` sends `n` elements of `v` as bytes. `input (v, n)` and
`output (v, n)` are the same two under their English names.

These are not procedures but constructs of the translator, and what `v` is
decides what an element is:

| `v` | An element is | `n` counts |
|---|---|---|
| The name of a vector | One element, at its declared width | elements |
| The name of a vector of words | One syllable, each word being its syllables in order | words |
| Anything else: a scalar holding an address, an expression | A whole cell, 45 bits | cells |

`n` is any expression, evaluated once before the transfer. `n` = 0 does
nothing and sets `СВВ` to 0.

### The bytes of an element

**An element travels as the bytes its declared width needs, the most
significant first.**

| Width in bits | Bytes |
|---|---|
| 1 … 8 | 1 |
| 9 … 16 | 2 |
| 17 … 24 | 3 |
| 25 … 32 | 4 |
| 33 … 40 | 5 |
| 41 … 45 | 6 |

A vector `список т[2×15]` holding 65 and 4097 is sent as `00 41 10 01`. A
45-bit cell is 6 bytes, the top three bits of the first always zero.

This is an encoding, as UTF-8 is for the text layer, but a fixed one: the
length comes from the declaration, not from the value, and every value has a
form. The price is that the bytes do not describe themselves: whoever reads
them needs the same declaration as whoever wrote them.

- **Output never refuses a value.** It stops only when the device fails
  (`СВВ` 3).
- **Input stops** at the end of input before an element (`СВВ` 1) or inside
  one (7), at a device failure (3), or when the bytes of an element hold a
  value wider than the element (5): for a 9-bit element, two bytes above
  `01 FF`. Those bytes are consumed.
- **What was transferred before a stop stays transferred**, and `СЧВВ`
  counts it. Nothing is added to the stream and nothing is expected in it:
  no line breaks, no length.
- **Output needs every element assigned.** An element never assigned fails
  as any such read does (`R_UNINIT`). A program sends the filled length or
  clears its vector first.

```
нужно ВводВывод;
начало
    список program[100×9];
    ВВОД(program, 100);          {200 bytes, or fewer: see СЧВВ}
    ВЫВОД(program, СЧВВ);
    стоп
конец*
```

### Choosing the layout

The rule above is what the translator does when the declaration says only
how wide the elements are. A program that must match bytes laid out by
someone else says so in its declaration, with a vector of words: each
syllable is transferred on its own, so syllables of 8 bits are single bytes
in the order written.

```
список слов запись[1×8:8:16:13];
ВВОД(запись, 1);             {1 + 1 + 2 + 2 = 6 bytes}
```

The same cells can be given another layout by laying a second vector over
them, of length zero: "one can provide the same space for vectors with
different identifiers and even with different structures" (PR74 p. 420).

```
список а[2×45];
список слов байты[0×8:8:8:8:8:5]; байты:=а;
ВЫВОД(байты, 2);             {each cell as six bytes, the last holding 5 bits}
```

### How they are translated

After open procedures are expanded, each construct in a file that has the
feature is replaced by a loop written in EPSILON. `ВВОД (v, n)` for a vector
of 9-bit elements becomes:

```
н:=n; и:=0; СВВ:=0; СЧВВ:=0;
ц: и=н? да к; и:=и+1;
   ьВвЭл(9); СВВ≠0? да к;
   v[и]:=ьэл; СЧВВ:=и; на ц;
к:
```

and `ВЫВОД (v, n)`:

```
н:=n; и:=0; СВВ:=0; СЧВВ:=0;
ц: и=н? да к; и:=и+1;
   ьВывЭл(v[и], 9); СВВ≠0? да к;
   СЧВВ:=и; на ц;
к:
```

- `н`, `и`, `ц`, `к` stand for names made new for each construct, spelt with
  a `.` so that no program can write them.
- `ьВвЭл`, `ьэл` and `ьВывЭл` are private names of `lib/ВводВывод.eps`: the
  closed procedures that take and send the bytes of one element of a given
  width, on the machine's byte commands. With the public `СВВ` and `СЧВВ`
  they are the contract between the two parts of the feature: change them in
  both or in neither.
- The width is passed as written in the declaration, a number or a constant.
- For a vector of words the middle line is repeated for each syllable, on
  `v[и, 1]`, `v[и, 2]` and so on, each with its own width. For an address
  the loop starts with `список в[0×45]; в:=v;` and works on `в[и]` with the
  width 45.
- A failure inside the loop is reported at the call, with the note
  `in expansion of the construct 'ВВОД'`.
- A vector is known by a declaration `список` anywhere in the program text.
  A name with no such declaration is taken as an address.
- The names `ВВОД`, `ВЫВОД`, `input` and `output` followed by `(` cannot be
  used for anything else in a file that needs ВводВывод.

## Names

| Name | Kind |
|---|---|
| `ВВОД`, `ВЫВОД`, `input`, `output` | Constructs of the translator |
| `ВВОД СИМВОЛА` | Open procedure |
| `ВВОД СТРОКИ`, `ВЫВОД СИМВОЛА`, `ВЫВОД СТРОКИ` | Closed procedures |
| `КОНЕЦ ВВОДА` | Constant, 1114112 |
| `СВВ`, `СЧВВ` | Scalars |

Every other name in the library begins with `ь` and is private to it
(`docs/program-header.md`, "Private names").

## What ВводВывод does not do

- The one-argument forms of the paper.
- Both layers on one stream.
- Characters in bulk into packed vectors. `ВВОД СТРОКИ` fills cells, and a
  loop on `ВВОД СИМВОЛА` does anything else.
- Numbers as text. `ВВОД СИМВОЛА` is enough to write that in EPSILON, and
  Katun prints them.
- Channels or files: only standard input and standard output. If they come,
  they come as a selecting procedure in a later version, in the manner of
  Katun's `КАНАЛ`.
- The procedures of the 1972 manual's listing 22 (`ввод`, `текст`, `лента`).
