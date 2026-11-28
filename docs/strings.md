# Strings: the `строки` extension

**Status: 0.1 of `строки-1`, implemented.** A language extension in
the sense of PE §1.3. Nothing here is a claim about historical EPSILON.

A file that selects the extension in its header may write text between double
quotes:

```
нужно Катунь, строки;
начало
    ТЕКСТ("сумма = "); ЧИСЛО(0, 0, 55); СТРОКА;
    стоп
конец*
```

## What it adds

**One token.** `"…"` is a string. It stays on one line and cannot contain a
double quote. It may be empty.

**One meaning.** A string is an operand. Its value is the address of a
*stored text* holding its characters.

Nothing else changes. Single quotes keep their one meaning, code names
(LS §3.5), with or without the extension.

## Stored text

A stored text occupies consecutive memory cells:

| Cell | Holds |
|---|---|
| first | the length *n*, in characters |
| next *n* | one character each, as a Unicode code point |

- Each string written in the program has its own stored text. Two strings
  with the same characters are two texts at two addresses.
- A stored text exists from the start of the program and keeps its address
  throughout. Executing the statement again does not create another.
- The cells are ordinary memory. A program may read them through a vector and
  may change them.

This is the format the Katun library's `ТЕКСТ` reads (`docs/katun.md`), but
the extension does not depend on Katun, nor Katun on it.

## Where a string may stand

Wherever a number may stand as an operand that is read:

| Place | Example |
|---|---|
| An actual parameter of a closed procedure | `ТЕКСТ("да")` |
| The right-hand side of an assignment | `т := "да"` |
| An input field of a machine command | `(…, "да", 0, r)` |
| Either side of a comparison | `т = "да"? да М` (compares addresses, not characters) |

A string is **not** allowed as a destination, in a subscript, in a
declaration, or as a shift count.

In an actual parameter of an open procedure a string is passed as a token,
like any other, and takes effect where it lands after expansion. Each place
it lands is a separate string.

## Scope

The extension applies to the file whose header names it, and to no other
(`docs/program-header.md`). A library that selects `строки` may use strings
in its own source; that does not allow them in the program, and the reverse.
A string is judged by the file it is written in: one in the body of an open
procedure counts for the file that declares the procedure, wherever it is
expanded, and one in an actual parameter for the file of the call.

In a file that has not selected it, a double quote in the program text is an
error, as it is today: a complete `"…"` is an illegal character
(`E_BAD_CHAR`), and an unclosed one is `E_UNTERMINATED_QUOTE`.

The header itself uses strings for `описание` regardless of this extension.

## Requirements

| | |
|---|---|
| Feature id | `строки-1`, an extension |
| Its file | `lib/строки.eps`, a header with an empty body (`docs/program-header.md`, "A feature in two parts") |
| Machine | Any. The stored-text format assumes a word can hold a Unicode code point (21 bits), which every machine's does |
| Other features | None |

## Not in version 1

- A way to write a double quote or a line break inside a string.
- Any operation on strings. Comparing, copying and measuring texts are for
  libraries written in EPSILON.
