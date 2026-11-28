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
| Text | a field, a number | `ВВОД ПОЛЯ(p, m)`, `ВВОД ЧИСЛА(x)` | Katun | `split`, a string used as a number |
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
- **Input and output go to the standard streams** until the program selects
  a file ([Files](#files)).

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
| Library | `lib/ВводВывод.eps` | `ВВОД СИМВОЛА`, `ВВОД СТРОКИ`, `ВЫВОД СИМВОЛА`, `ВЫВОД СТРОКИ`, the procedures for files, `КОНЕЦ ВВОДА`, `СВВ`, `СЧВВ` |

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
| Machine | `ФЭСМ-4`, for its commands: characters and bytes each way, channels and files (`docs/fesm.md`) |
| Other features | None |

## Status: `СВВ`

Every procedure and construct sets the scalar `СВВ` (состояние
ввода-вывода) before it is done. It begins with `СВ`, as the scalars that
connect a program to the standard procedures do in the 1972 manual.

| `СВВ` | Meaning | Set by |
|---|---|---|
| 0 | Done | all |
| 1 | The input has ended | input |
| 2 | Input that is not a character, when the machine reports it | `ВВОД СИМВОЛА`, `ВВОД СТРОКИ`, `ВВОД ПОЛЯ`, `ВВОД ЧИСЛА` |
| 3 | The device failed, on input or on output; also a channel that is not open, or not open for that direction | all |
| 4 | The line or the field is longer than the room given | `ВВОД СТРОКИ`, `ВВОД ПОЛЯ` |
| 5 | The bytes read hold a value wider than the element | `ВВОД` |
| 6 | A value that is not a character | `ВЫВОД СИМВОЛА`, `ВЫВОД СТРОКИ` |
| 7 | The input ended inside an element | `ВВОД` |
| 8 | The file was not opened | `ФАЙЛ` |
| 9 | The channel is not an opened file, or the file refused; nothing has changed | `ЗАКРЫТЬ ФАЙЛ`, `ПЕРЕМОТАТЬ`, `ПОЗИЦИЯ` |
| 10 | There is no number at this place | `ВВОД ЧИСЛА` |
| 11 | The number is above 68 719 476 735 | `ВВОД ЧИСЛА` |

A program may test `СВВ` and may ignore it. Nothing here ends the program
for a condition of the outside world. `СВВ` is 0 before the first call.

## Count: `СЧВВ`

The scalar `СЧВВ` (счётчик ввода-вывода) says how much the last transfer of
more than one unit moved, whether it finished or stopped early.

| After | `СЧВВ` is |
|---|---|
| `ВВОД(v, n)`, `ВЫВОД(v, n)` | The elements transferred in full: elements of a vector, whole words of a vector of words, cells from an address. `n` when `СВВ` is 0 |
| `ВВОД СТРОКИ(p, m)`, `ВВОД ПОЛЯ(p, m)` | The characters stored, the same as the length cell |
| `ВВОД ЧИСЛА(x)` | The digits read, leading zeros included |
| `ВЫВОД СТРОКИ(p)` | The characters of the text sent, not counting the line break |

`ВВОД СИМВОЛА` and `ВЫВОД СИМВОЛА` do not change it. It is 0 before the
first call.

## Text: characters, lines, fields and numbers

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

### `ВВОД ПОЛЯ(p, m)`

Reads the next field of the current line and stores it from address `p` as
a stored text of at most `m` characters, like `ВВОД СТРОКИ`. A field is a
run of characters with no separator in it.

- **Separators** are the space (32), the tab (9) and the carriage return
  (13). Any number of them before the field is skipped.
- **The line break is not skipped.** Standing where a field should begin, it
  is taken and the field is empty. So an empty field means the end of the
  line, and a program that counts the fields of a line can do it.
- **The character after the field waits.** The separator or line break that
  ends a field is left for the next call, of this or any other text
  procedure.

| `СВВ` | Length | Meaning |
|---|---|---|
| 0 | 1 … `m` | A field |
| 0 | 0 | The line has ended; its line break is taken |
| 1 | 0 | The input has ended. A last line without a line break ends this way, with no empty field before it |
| 4 | `m` | The field is longer than `m`. The first `m` characters are stored and the rest is the next field. With `m` 0, any field |
| 2, 3 | what was read | As for `ВВОД СТРОКИ` |

A field that the end of the input cuts short is whole, `СВВ` 0.

```
нужно ВводВывод, Катунь;
начало
    список П[21×45];
    полей:=0;
Ц:  ВВОД ПОЛЯ(П, 20);
    СВВ=1? да К;
    П[1]=0? да Строка;
    полей:=полей+1; на Ц;
Строка: ЧИСЛО(0, 0, полей); СТРОКА; полей:=0; на Ц;
К:  стоп
конец*
```

This prints how many fields each line has.

### `ВВОД ЧИСЛА(x)`

Reads the decimal number that stands at this place of the line into `x`. An
open procedure, like `ВВОД СИМВОЛА`.

- **Before the number** spaces, tabs and carriage returns are skipped, and
  nothing else: not a line break, not a sign, not a letter.
- **The number** is the digits `0` to `9` that follow, as many as there are.
  `СЧВВ` is how many digits were read, so `007` is 7 with `СЧВВ` 3. That is
  what a program needs to read a fraction: the digits after the point, and
  how many there were.
- **The character after the number waits** for the next call.

| `СВВ` | `x` | `СЧВВ` | Meaning |
|---|---|---|---|
| 0 | the number | 1 or more | A number |
| 1 | 0 | 0 | The input has ended |
| 10 | 0 | 0 | The next character is not a digit. It waits; nothing but separators is taken |
| 11 | 0 | the digits | The number is above 68 719 476 735, the largest the machine's arithmetic takes. All its digits are taken |
| 2, 3 | what was read | the digits | As for `ВВОД СИМВОЛА`, in the middle of a number |

It does not cross a line break: at the end of a line it gives `СВВ` 10 until
the line break is taken, by `ВВОД ПОЛЯ` (an empty field), `ВВОД СТРОКИ` or
`ВВОД СИМВОЛА`. There are no negative numbers (LS §4), so a `-` is not a
digit.

```
нужно ВводВывод, Катунь;
начало
    сумма:=0;
Ц:  ВВОД ЧИСЛА(x);
    СВВ=1? да К;
    СВВ=0? да Плюс;
    ВВОД СИМВОЛА(прочее); на Ц;
Плюс: сумма:=сумма+x; на Ц;
К:  ЧИСЛО(0, 0, сумма); СТРОКА; стоп
конец*
```

This adds up the numbers of its input, whatever stands between them.

**Positions.** The character that waits after a field or a number is
treated as the one after a cut line: `ПОЗИЦИЯ` gives its place, and `ВВОД`
of bytes from a file begins with it ([Files](#files)).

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

**A scalar is taken as an address, not as a value.** `ВЫВОД(сумма, 1)`
sends the cell whose address is in `сумма`, not `сумма` itself; that is
`ВЫВОД(↑сумма, 1)`. Since the first is far more often a slip than an
intention, the translator warns, `W_VALUE_AS_ADDRESS`, when the first
argument is a name that is not a vector and that the program nowhere gives
an address: by `x:=↑…`, by `x:=` a vector's name, as a formal of a closed
procedure, or as a label. The check reads the text and does not follow
values: an address that reaches the scalar another way, as in `p:=q`,
still draws the warning.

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
  one (7); for a vector of words the element is the word, so input that
  ends between two syllables of one word is 7. It stops also at a device
  failure (3), or when the bytes of an element hold a value wider than the
  element (5): for a 9-bit element, two bytes above `01 FF`. Those bytes
  are consumed.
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

- A file that has ВводВывод cannot declare a procedure named `ВВОД`,
  `ВЫВОД`, `input` or `output`: `E_DUP_NAME`. Its calls would be taken for
  the construct.
- `н`, `и`, `ц`, `к` stand for names made new for each construct, spelt with
  a `.` so that no program can write them.
- `ьВвЭл`, `ьэл` and `ьВывЭл` are private names of `lib/ВводВывод.eps`: the
  closed procedures that take and send the bytes of one element of a given
  width, on the machine's byte commands. With the public `СВВ` and `СЧВВ`
  they are the contract between the two parts of the feature: change them in
  both or in neither.
- The width is passed as written in the declaration, a number.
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

## Files

All input comes from the current input channel and all output goes to the
current output channel. Both start as the standard streams. A program opens
a file, gets a channel number, and selects it; nothing else about input and
output changes.

```
нужно ВводВывод, строки;
начало
    список С[81×45];
    ФАЙЛ("данные.txt", ДЛЯ ЧТЕНИЯ, к);
    СВВ≠0? да Нет;
    КАНАЛ ВВОДА(к);
Ц:  ВВОД СТРОКИ(С, 80);
    СВВ≠0? да К;
    ВЫВОД СТРОКИ(С); на Ц;
К:  ЗАКРЫТЬ ФАЙЛ(к);
Нет: стоп
конец*
```

This prints the file `данные.txt` on standard output.

| Procedure | Does | `СВВ` |
|---|---|---|
| `ФАЙЛ(имя, режим, к)` | Opens the file named by the stored text `имя` and puts its channel number into `к` | 0, or 8 with `НЕТ КАНАЛА` in `к` |
| `КАНАЛ ВВОДА(к)` | All later input comes from channel `к` | 0 |
| `КАНАЛ ВЫВОДА(к)` | All later output goes to channel `к` | 0 |
| `КАНАЛЫ(в, ы)` | Puts the selected input channel into `в` and the selected output channel into `ы`, so that a procedure can change one and put it back | unchanged |
| `ЗАКРЫТЬ ФАЙЛ(к)` | Closes the channel. If it was selected, that direction returns to the standard stream | 0; 3 if it is closed but its last output could not be written; 9 if `к` is not an opened file: nothing changes then, the selection included |
| `ПЕРЕМОТАТЬ(к, n)` | The next transfer on channel `к` will be at byte `n` from the start of the file | 0, or 9 |
| `ПОЗИЦИЯ(к, x)` | Puts into `x` the byte at which the next transfer on channel `к` will be | 0, or 9 |

| Mode | Opens for | A file that exists | A file that does not |
|---|---|---|---|
| `ДЛЯ ЧТЕНИЯ` | Input | Is read from its start | Is not opened |
| `ДЛЯ ЗАПИСИ` | Output | Loses its contents | Is created |
| `ДЛЯ ДОПИСЫВАНИЯ` | Output, added at its end | Is kept | Is created |
| `ДЛЯ ПРАВКИ` | Both | Is kept, and both start at its beginning | Is not opened |

- **Channel numbers.** 0 is standard input, 1 standard output, 2 standard
  error: `КАНАЛ ВЫВОДА(2)`. Opened files are 3 and up, at most 61 at once.
- **The name** is a stored text: a string, with `строки`, or one the program
  built. It means what the host says it means; nothing limits what a program
  may open (`docs/fesm.md`, "Channels").
- **Selecting does not check.** A channel that is not open, or not open for
  that direction, shows at the next transfer, as `СВВ` 3. `НЕТ КАНАЛА` is
  such a channel, so a program that ignores a failed `ФАЙЛ` does not
  quietly use the standard streams instead, even if it goes on to close
  that channel.
- **A file opened `ДЛЯ ПРАВКИ`** is selected with both `КАНАЛ ВВОДА` and
  `КАНАЛ ВЫВОДА`; it has one position for both.
- **Positions are in bytes**, in the text layer as well.
- **The length of a file** is its `ПОЗИЦИЯ` right after it is opened
  `ДЛЯ ДОПИСЫВАНИЯ`. On such a channel `ПЕРЕМОТАТЬ` does not change where
  output goes: it is always added at the end.
- **A character left waiting** after a cut line has not been taken yet:
  `ПОЗИЦИЯ` gives the byte it starts at, and a `ВВОД` of bytes on a file
  begins with it. On standard input, which cannot be moved back, `ВВОД`
  of bytes loses it. It is dropped when the input
  channel is selected, positioned or closed. A `ПЕРЕМОТАТЬ` or
  `ЗАКРЫТЬ ФАЙЛ` that is refused (`СВВ` 9) changes nothing, and the
  character stays.
- **Closing.** Output to a file is safely written when the file is closed.
  A file still open at `стоп` is closed then; a failure of that late
  writing no longer reaches the program, and ends the run with exit 2.
- **Katun** prints through the current output channel; its `КАНАЛ(к)` is
  `КАНАЛ ВЫВОДА(к)`.

The current channels are state inside the library. That is the price of
keeping every input and output call as short as it was.

## Names

| Name | Kind |
|---|---|
| `ВВОД`, `ВЫВОД`, `input`, `output` | Constructs of the translator |
| `ВВОД СИМВОЛА`, `ВВОД ЧИСЛА` | Open procedures |
| `ВВОД СТРОКИ`, `ВВОД ПОЛЯ`, `ВЫВОД СИМВОЛА`, `ВЫВОД СТРОКИ` | Closed procedures |
| `ФАЙЛ`, `ПОЗИЦИЯ`, `КАНАЛЫ` | Open procedures |
| `ЗАКРЫТЬ ФАЙЛ`, `КАНАЛ ВВОДА`, `КАНАЛ ВЫВОДА`, `ПЕРЕМОТАТЬ` | Closed procedures |
| `КОНЕЦ ВВОДА` | Constant, 1114112 |
| `ДЛЯ ЧТЕНИЯ`, `ДЛЯ ЗАПИСИ`, `ДЛЯ ДОПИСЫВАНИЯ`, `ДЛЯ ПРАВКИ` | Constants, 1 to 4 |
| `НЕТ КАНАЛА` | Constant, 4095 |
| `СВВ`, `СЧВВ` | Scalars |

Every other name in the library begins with `ь` and is private to it
(`docs/program-header.md`, "Private names").

## What ВводВывод does not do

- The one-argument forms of the paper.
- Both layers on one stream.
- Characters in bulk into packed vectors. `ВВОД СТРОКИ` fills cells, and a
  loop on `ВВОД СИМВОЛА` does anything else.
- Numbers with a sign, a fraction or another base, and printing numbers.
  `ВВОД ЧИСЛА` and `ВВОД СИМВОЛА` are enough to read the first three in
  EPSILON; Katun prints.
- Removing or renaming files, or listing a directory.
- The procedures of the 1972 manual's listing 22 (`ввод`, `текст`, `лента`).
