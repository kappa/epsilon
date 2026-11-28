# Programs from the 1972 monograph

**Status: everything is in the corpus.**

The monograph [SYS72] (*ЭПСИЛОН — система автоматизации программирования
задач символьной обработки*, Новосибирск, 1972) holds, beside the formal
definition that LS restates, EPSILON text of four kinds. This document says
what of it is in `tests/corpus/sys72/` and what was changed on the way.

| In the book | Pages | Here |
|---|---|---|
| Examples in the formal chapters | 21–33, 47–51 | 19 programs, run on `ФЭСМ` or checked on `М220` / `БЭСМ6` |
| The image of every statement form on the M-220 | 96–103 | `statement-forms`: each form once, run on `ФЭСМ` |
| The syntax checker of EPSILON-B | 89–95 | `besm6-syntax-checker`, proofread against the page images, checked on `БЭСМ6` |
| The main block of the EPSILON-M translator | 61–88 | `m220-translator-main-block`, 1,047 lines read from the page images |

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

## The main block of the EPSILON-M translator

`m220-translator-main-block.eps` is the listing of pp. 61–88: the block that
turns a checked program into M-220 commands, 30 closed procedures and a main
part. The book says of it (p. 61) that the authors wrote the algorithm in
EPSILON first and then, having no translator, converted it to machine code
by hand; that it shows an early stage; and that about 200 commands of its
constant tables are replaced by a line of dots.

It is full of M-220 commands, several of which it builds or changes while
running (`МБ L1:=МБ1+чт;` writes the command under `МБ L1`), so it can only
be checked.

**Where it stands.** After the changes below the whole text is accepted on
`М220`, the five significant characters of names included. Getting there
removed the last special rule of that machine: the manual requires a formal
to be a name not used before, and this text gives the formal `s1` to two
procedures, `П2 (s1)` on p. 70 and `В текст (s1, s2)` on p. 71.

**Ours.** `начало` before the first line; `L: стоп` and `конец*` after the
last. `L` is where the block hands over to the final block; the listing
jumps to it and does not contain it. The line of dots on p. 88 is left out.

**Renamed.** The scalar `код` is `пркод`. The labels `начало`, `конец` and
`на` are `НАЧАЛО`, `КОНЕЦ` and `НА`. (`на1` and `на2` are ordinary names.)
The label `id` inside the procedure `id` is `id0`.

**Misprints fixed.**

| Page | Printed | Here |
|---|---|---|
| 62 | A `код` declaration ended by `,` (six times), by `:` (twice) or by nothing (twice) | `;` |
| 64 | `константа Г15='70020'` a second time (first on p. 63) | Left out |
| 64 | `выб≤l ОМА? да В2` | `l выб≤l ОМА` |
| 64–70 | `Замкнутая` (six times) | `замкнутая` |
| 66 | `счзап≠4? да Res 3` with no `;` | `;` |
| 67 | `I1 [ФР]:=ид? на Фα10` | `I1 [ФР]:=ид; на Фα10` |
| 67, 84 | `'закркав'` | `'закаркав'`, as declared |
| 68, 71 | `k` (Latin) in `Met [i]:=k+1` and `R9:=k+1` | `к`, the command counter (note on p. 66) |
| 68 | `ФР:=ид:=0` | `ФР:=0; ид:=0` |
| 69, 75 | `t1='цифра'? да …` | `t1 ∈ 'цифра'`: the code is a range |
| 69, 82 | `кав`, `цифра`, `нуль`, `метка`, `←` used as codes with no quotes | Quoted |
| 70 | `RR2;` | `RR2:` |
| 70 | The free text of `П5` contains the word `начало` | `Начало`: free text ends at `начало` |
| 71 | `Память [s1]` | `ПАМЯТЬ`, as declared |
| 71 | `s2:=0? да ВВ` | `s2=0?` |
| 72 | `SL:≠I2 [R8]` | `SL:=I2 [R8]` |
| 72 | `R3: конец;` in `СОС`, while `R3` is a scalar on pp. 86–87 | The unused label left out |
| 73, 86 | `SL3`, `SL1` | `SL[3]`, `SL[1]` |
| 75, 85 | A statement ended by `,` | `;` |
| 76 | `на Arq18` | `Arg18` |
| 76 | `да Arg14` has no target, and the statement after `на Arg18;` has no label | That statement is labelled `Arg14` |
| 76 | `команда; да Arg18` | `на Arg18` |
| 77, 85 | `Arg18;`, `ПРОЦ1;`, `окончание;` | A label, `:` |
| 79 | `lConst:=Const+1` | `l Const:=l Const+1` |
| 79 | `γ:=0; ? да нач2` | `γ=0? да нач2` |
| 79–82 | A missing `;` (seven times) | `;` |
| 80 | `да на3`; no such label, and `на2` is never used | `да на2` |
| 81 | `t2=t1;`, `t2:='&'? да Р2`, `R1=ком 2;` (p. 82), `R1 : s;` (p. 83) | `:=` and `=` as the sense requires |
| 81 | A second `УМН :` on `ком 1:='14'`, while `да УМН1` has no target | `УМН1:` |
| 82 | `ком 1:='0,4'` | `'04'`, the declared code |
| 87 | `(4, Г12; R5; R1)` | Commas |
| 87 | `12[R2]:=SL` | `I2[R2]` |
| 88 | `(700, 0200,. 0, 0)` | No dot |

**Left as printed, though doubtful.**

- `t` where the symbol just fetched is `t1`: in `СОС`, `АДРЕС`, `Arg 1`,
  at `нач6`, and all through the recognition of declarations (pp. 84–85).
- `П1 (5, Ск1)` in `ВЫБ`, where the free text of `П1` gives the other
  standard name for it.
- `ВЫБ(Ск)` in `Arg 2`, `ФР1:=ФР←1` in `кодировка`, `st:=st1+1` in
  `Экономия`, `ts[z]`, `i≤5? да АД4`, two identical tests in `Фα`.
- `константа ПОРQ=1000 0000 0000 0000` with no quotes, hence binary; the
  M-220 image table has the octal `'100 0000 0000 0000'` for the same use.

**What the listing shows about the language.**

- A label of a table word is used as a variable with an initial value:
  `R13: (0, 0, 0, 1);` is assigned, read, and used as a subscript
  (`ТХ[R13]`). A label that is data may be a subscript here for that reason.
- The value of a pattern code is used in arithmetic: `s:='Const'+i`.
- The address of a label on an empty statement marks the end of the program
  text: `КТХ: ;` and `R1:=↑ КТХ`.
- Constants are kept one cell per distinct value (procedure `КОНСТ`).
- Keywords and names share spellings freely; on the page the keywords are
  bold.
