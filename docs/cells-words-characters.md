# Cells, words, characters and bytes

**Status: reference. It describes how this project uses four terms; the
facts about `ФЭСМ` in it are implemented.**

Four words are easy to mix up when a program moves data in or out. This
document fixes what each means here. The Russian terms are the authors'
(LS Appendix D).

## Cell

A cell (`ячейка`) is the unit of memory. It has an address, and on `ФЭСМ` it
holds 45 bits. Everything a program stores is in cells.

An address always names a whole cell. `↑A[7]` is the address of the cell
that contains element 7, not of the element (LS §6.4).

A cell does not know what is in it.

## Word

The term has two uses.

- **The machine word** is the value a cell holds: 45 bits on `ФЭСМ`. The cell
  is the container, the word the content.
- **A `слово`** is a declared name for one cell with a way of cutting it into
  syllables: `слово SL [1 : 17 : 12 : 15]` is one cell seen as four parts. A
  scalar is a named cell with no cutting.

A vector cuts cells the other way: `список A [100×9]` keeps five 9-bit
elements in each cell.

Elements and syllables are views of parts of cells. They have widths and
numbers. They have no addresses of their own.

## Character

A character (`символ`) is not a unit of storage. It is a meaning given to a
number.

The language has no characters. It has numbers, and codes, by which a
program says which numbers it treats as which symbols (LS §4.3). The
authors' programs choose their own 9-bit codes.

Characters exist at the devices. The reader and the printer of `ФЭСМ` trade
in Unicode code points: one value per character, below 1 114 112, which
needs 21 bits. A program that asks for characters never sees the bytes of an
encoding.

Where a program keeps a character is its own choice:

| Kept as | Example | Characters per cell |
|---|---|---|
| A whole cell | A stored text of `строки`; Katun's line | 1 |
| A packed element | `список текст [n×9]`, the authors' habit | 5, for codes up to 511 only |
| A packed element wide enough for any code point | `список текст [n×21]` | 2 |

## Byte

A byte is the other thing the outside world counts in: a number from 0 to
255, the 8-bit unit of every present-day computer and of every file. It too
exists at the devices and not in memory: `ФЭСМ` has no 8-bit cells.

The machine has a byte reader and a byte printer beside the character ones,
on the same two streams. Nothing is decoded: a program that asks for bytes
gets exactly what is there, and is responsible for what they mean.

A character and a byte are different units. The letter `я` is one character,
1103, and two bytes, `D1 8F`. A stream is treated as text or as bytes, not
both.

## Side by side

| | A unit of | On `ФЭСМ` | Has an address |
|---|---|---|---|
| Cell | Memory | 45 bits | Yes |
| Machine word | The value that fills a cell | 45 bits | It is in a cell |
| Element, syllable | A part of a cell | Declared, 1 to 45 bits | No |
| Character | What a device delivers or accepts as text | A number below 1 114 112 | No |
| Byte | What a device delivers or accepts raw | A number below 256 | No |

## Two rules that follow

**A transfer has two units.** One is what the device counts in, the other
what memory counts in, and a description of an input or output procedure
names both. The authors' machine had a device that counted in words, so "a
pointer to the first memory cell and the length of the information" (PR74
p. 432) was complete: one word, one cell. `ФЭСМ` has devices that count in
characters and in bytes, and neither is a cell. So a transfer always
involves a rule for turning one unit into the other: for text, one character
to a cell or element; for bytes, as many bytes as the declared width of the
element needs.

**A procedure that is given an address fills cells.** Elements have no
addresses, and the head of a vector does not carry its element width. So
text taken in by a library procedure lands one character to a cell. Only
the translator knows a vector's element width, which is why the transfer
that fills elements is a construct of the translator and not a procedure.

## Documents that must agree with this one

A change to any of the facts above is a change to these as well. Check them
together.

| Document | What it states that this one relies on |
|---|---|
| `docs/fesm.md`, "Decisions" | The cell is 45 bits; memory is addressed by cell; how elements and syllables are placed in a cell; that a value too wide for an element is a failure |
| `docs/fesm.md`, "Machine commands" | The printer and the reader work in code points, the byte printer and byte reader in bytes, and which values the readers give |
| `docs/machines.md`, "Rules" | The word size of each machine |
| `docs/strings.md` | A stored text keeps its length and then one code point per cell |
| `docs/katun.md`, "The line" | Katun's line holds one code point per cell |
| `docs/ir.md`, "Memory model" | Addresses, static cells, the data area |
| LS §§2.2, 2.6, 4.2–4.4, 6.4 and Appendix D (upstream) | The terms themselves; that an address is a cell's. Not ours to edit: if LS changes, this document follows |

A document that describes a procedure for input or output must name both
units of the transfer, as the first rule above requires.
