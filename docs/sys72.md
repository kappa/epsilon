# Programs from the 1972 monograph

**Status: the small examples and the EPSILON-B syntax checker are corpus
programs; the EPSILON-M translator is not imported yet.**

The monograph [SYS72] (*ЭПСИЛОН — система автоматизации программирования
задач символьной обработки*, Новосибирск, 1972) holds, beside the formal
definition that LS restates, EPSILON text of four kinds. This document says
what of it is in `tests/corpus/sys72/` and what was changed on the way.

| In the book | Pages | Here |
|---|---|---|
| Examples in the formal chapters | 21–33, 47–51 | 19 programs, run on `ФЭСМ` or checked on `М220` / `БЭСМ6` |
| The image of every statement form on the M-220 | 96–103 | `statement-forms`: each form once, run on `ФЭСМ` |
| The syntax checker of EPSILON-B | 89–95 | `besm6-syntax-checker`, proofread against the page images, checked on `БЭСМ6` |
| The main block of the EPSILON-M translator | 61–88 | Not yet |

## How the printed text is written here

The book is the record; a corpus program is a working copy.

| Printed | Here |
|---|---|
| ‘ ’ around code names and octal constants | `'` |
| `—` for subtraction | `−` |
| `ε`, `ε̄` | `∈`, `∉` |
| A keyword used as a name (`код`, `начало`, `слово` …) | Renamed; in print keywords were marked symbols (`docs/upstream.md`) |
| `Замкнутая` | `замкнутая` |
| An example given as a bare declaration or statement | Set in a program of ours, which declares what it needs and dumps a result |

## Changes to single examples

| Program | Printed | Here | Why |
|---|---|---|---|
| `closed-procedures` | `замкнутая процедура Q начало` (p. 27) | `; ` after `Q` | The grammar on the same page requires it |
| `constant-vector` | `A:=↑L` and later `A:=↑M` (p. 51) | `↑L` | One label, misprinted once |
| `statement-forms` | `c:=a > b` between `&` and `⊕` (p. 100) | `c:=a ∨ b` | The image is the M-220 "or" |
| `vector-placement` | `A:=128` places a vector at cell 0200 | Assigned, then replaced before use | On `ФЭСМ` that cell is not the program's to use |

## What the examples confirm

- `constant-vector` is the book's own recipe for a vector with given
  contents (§2.7.3): a table of commands under a label, a vector of length 0,
  `A:=↑L`. The book says the first six elements are then 70000+i (octal),
  and on `ФЭСМ` they are.
- `assignment-loses-bits` is the book's example of an assignment "only a
  concrete representation can interpret" (p. 29). `ФЭСМ` fails,
  `R_WIDTH_OVERFLOW`.
- `end-of-program-address` takes the address of a label on an empty
  statement, as the translator does with `КТХ` (p. 63). Accepted on the
  historical machines only (`docs/machines.md`).

## The EPSILON-B syntax checker

`besm6-syntax-checker.eps` is the listing of pp. 90–95, read from the page
images. The book gives it as a fragment: it has no `начало`, it uses three
tables and a procedure it does not print, and it leaves through two labels
that belong to other blocks. It contains BESM-6 commands, so it is checked,
not run.

**Ours, to make it a program.**

| Added | The book says |
|---|---|
| `начало`, and `конец*` at the end | |
| `список ТАБЛШКАЛ [256×48], ТАБУЗЛОВ [64×48], ТАБВЕТВЕЙ [512×48];` | The declarations "are not given here" (pp. 92, 94). The lengths are ours |
| `замкнутая процедура ОШИБКА (N); начало конец;` | "The closed procedure ОШИБКА (N), not described here, prints a text with number N and part of the context" (p. 92) |
| `выход СК: стоп;` and `НАЧТРАНС: стоп` | The exit from the block, and the entry of the translation block |
| `'['=10001100` | The code is used (p. 92) and never declared. The value is ours |
| `'слово'=10101011` | Printed as a bare name after the `;` that ends the declaration (p. 91). The value is ours, the next after `'константа'` |

**Misprints fixed.**

| Page | Printed | Here |
|---|---|---|
| 90 | No comma after `ДВОИЧЧИСЛО=…` | Comma |
| 91 | `t≠'откркавычка' да ОР6` | `?` added |
| 92 | `понятие=ЧИСЛО?. да выход СК` | No dot |
| 92 | `понятие: ЧИСЛО;` | `:=` |
| 93 | `t='конст'? да выход СК` | `'константа'`, the code that is declared |
| 93 | `t≠';' да выход СК` | `?` added |
| 94 | `ЗАККВАДСКОБ` | `ЗАККВАДРСКОБ`, as declared |

**Renamed.** The scalars `процедура` and `слово` are `проц` and `слв`. On
the page they are in italics, as names are, and the keywords are in bold.

Left as printed: `t<8? да выход СК` at the head of mode 1 (p. 92), which
looks too narrow for "the name continues" but may rest on the unprinted
table.
