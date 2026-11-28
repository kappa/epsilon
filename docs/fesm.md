# The ФЭСМ-3 machine

Choices of the machine `ФЭСМ-3`, the default machine of the translator. None
of this is a claim about historical EPSILON. ФЭСМ is the machine PE calls `portable-45`.

Version 2 is version 1 with one machine command, the printer
([Machine commands](#machine-commands)). It replaces version 1: the
translator keeps no earlier version, and `машина ФЭСМ-1;` is
`E_FEATURE_UNKNOWN`. What a machine is, and the rules every command set of
this project follows, are in `docs/machines.md`.

This document is the resource and behaviour disclosure that LS §9.4 asks of an
implementation. It fills the "TBD" rows of PE §2 for the `epsilon` translator.
"LS" and "PE" are the upstream documents named in `docs/upstream.md`.

`epsilon --print-config` reports the resolved configuration (PE §6):

```
language: Эпсилон-1972
machine: ФЭСМ-3 (default)
extensions: (none)
services: (none)
libraries: (none)
backend: vm
```

The one built-in feature is the extension `строки-1` (`docs/strings.md`),
accepted on every machine. Any other name in `нужно` or `--need` is looked
for as a needed file in the library directories, and fails with
`E_FEATURE_UNKNOWN` if there is none (`docs/program-header.md`, "Needing a
file").

## Decisions

| Area | Decision | Failure code |
|---|---|---|
| Word | 45 bits in a `uint64_t`; upper 19 bits always zero | |
| `+ − × /` | Both operands and the result must be ≤ 2³⁶−1 = 68719476735 | `R_ARITH_RANGE` |
| `−` below zero | Failure | `R_NEGATIVE` |
| `/` by zero | Failure; otherwise integer part of the quotient | `R_DIV_ZERO` |
| `& ∨ ⊕`, comparisons | Full 45-bit unsigned | |
| `← →` | The count is any operand, 0…45. A larger count is `E_SHIFT_COUNT` when it is a number, a constant or a code, else a failure at run time. Bits leaving the word are dropped, zeros enter; a count of 45 gives 0 | `E_SHIFT_COUNT`, `R_SHIFT_COUNT` |
| Value of a code | Its pattern with every `*` as 0; for a range, the lower end (LS §4.3) | |
| `↑` of a number, a constant or a code | The address of a cell that holds the value. Equal values share one cell, whatever they were written as. The cells follow the data words; they are ordinary writable memory, and writing one does not change the constant, only what the same address shows later. The M-220 translator shared such cells in the same way (procedure `КОНСТ`, [SYS72] p. 67). Taking such an address draws a warning | `W_CONSTANT_ADDRESS` |
| Value too wide for a syllable / vector element | Failure | `R_WIDTH_OVERFLOW` |
| Memory | Word-addressed. Address 0 is never valid. Cells 1…S are static: one per scalar, word and vector head, in textual order of first appearance (destination before right-hand side). The stored texts of strings (`строки`, `docs/strings.md`) follow in T cells S+1…S+T, then the data words ([Data words](#data-words)), one cell each, then the cells of addressed constants, all defined from the start and writable. The heap starts after them, bump-allocated, never freed. Default limit 1 048 576 words (`--memory`) | `R_OUT_OF_MEMORY` |
| Vector declaration | Allocates ⌈len / ⌊45/width⌋⌉ fresh cells each execution. Zero cells needed ⇒ head := 0 | |
| Element / syllable access | Element number 0 fails; the computed cell must lie in 1…heap top. No per-vector bounds check (heads are freely reassignable, LS §2.6) | `R_INDEX_ZERO`, `R_BAD_ADDRESS`, `R_SYLLABLE_INDEX` |
| Uninitialised storage | Per-bit "defined" mask. A whole-cell write defines all 45 bits; a syllable or element write defines only its bits. A read narrower than the word (a syllable, or a vector element narrower than 45 bits) fails unless all its bits are defined. A whole-word read (a scalar, word, vector head, element of a vector of words or 45-bit vector element) fails unless at least one bit is defined, and sees undefined bits as zero | `R_UNINIT` |
| `∈` on pattern of n bits | True iff value < 2ⁿ and `lo ≤ (value & mask) ≤ hi` | |
| Evaluation order | Right-hand side operands left to right, then destination subscripts | |
| Closed call | Each actual is assigned to its formal in turn, left to right, so an actual that names an earlier formal sees its new value ([SYS72] §1.6.5.3). A call has parentheses exactly when it has actuals; `П()` is `E_SYNTAX`. Return stack depth 1024. Recursion runs mechanically on the shared global formals; no reentrancy is promised. A taken `на` or conditional jump whose target lies outside the body of the procedure on top of the return stack abandons that call (LS §7.8), repeatedly, until the target is inside the top call's body or the stack is empty | `R_CALL_DEPTH`, `R_RETURN_WITHOUT_CALL` |
| Reaching `конец*` | Failure | `R_FELL_OFF_END` |
| Step limit | `--max-steps N`, default unlimited | `R_STEP_LIMIT` |
| Machine commands | Only those of [Machine commands](#machine-commands); any other is rejected at translation | `M_COMMAND` |
| Labels as data | A label on a parenthesised word may be used as data and makes it a [data word](#data-words). Any other label used as data is rejected at translation | `M_LABEL_AS_DATA` |
| Reaching a data word | Failure | `R_DATA_EXECUTED` |
| Printer character | The value sent must be a Unicode scalar value: 0…0xD7FF or 0xE000…0x10FFFF | `R_BAD_CHARACTER` |
| Significant name length | Whole name | |
| Names beginning `ь` or `Ь` | Private to the file they are written in (`docs/program-header.md`, "Private names"), in the main file too. Under `--strict-1972` a value, program or code name beginning so is rejected at its declaration or first use (LS §3.5) | `E_RESERVED_NAME` |
| A name used in two files | One name. Declaring it again, of any kind, or using another file's procedure or label as a value, is a clash, reported in the file loaded later and citing the other (`docs/program-header.md`, "Names shared between files") | `E_DUP_NAME` |
| `список слов` | Supported, as on every machine here | |
| Open procedure declared inside another | An ordinary declaration: it can be called whether or not the outer procedure is, and it is left out when the outer body is inserted, so expanding the outer procedure twice does not declare it twice ([SYS72] §1.7.3.1). A formal of the outer procedure may not be mentioned inside it. A call with no actuals has no parentheses | `E_OPEN_FORMAL_IN_INNER`, `E_OPEN_SYNTAX` |
| Subscripts and vector lengths | A number, a constant, a scalar, or also a whole word or a data label; LS §6.5 has only the first three, and the authors' 1973 programs subscript by whole words | |
| Limits | Source ≤ 16 MiB (each needed file too); open-procedure nesting ≤ 256; open- and closed-procedure declaration nesting ≤ 256 each (`E_NESTING`); expanded program ≤ 4 000 000 tokens; files needing files ≤ 256 deep | `E_SOURCE_TOO_BIG` (`E_LIBRARY` for a needed file), `E_OPEN_DEPTH`, `E_NESTING`, `E_OPEN_SIZE`, `E_FEATURE_DEPENDENCY` |

Further facts of this implementation:

- `--memory N` makes cells 1…N usable. N must be a positive decimal number.
  A host allocation failure while growing memory within that limit is also
  `R_OUT_OF_MEMORY`, not a crash.
- `--max-steps N` fails on the instruction after the N-th; `--max-steps 0`
  means unlimited, the default.
- Syllable number 0 is `R_SYLLABLE_INDEX`, like a syllable number above the
  word's syllable count.
- Subscript sums and differences (`A[i+j]`, `A[i−j]`) are not subject to the
  36-bit arithmetic range. Only `R_NEGATIVE` (for a difference below zero) and
  the address check (`R_BAD_ADDRESS`) apply.
- `E_OPEN_SIZE` also caps the total number of tokens copied during
  substitution, not only the size of the expanded program, so chains of
  empty-bodied open procedures cannot run for unbounded time.
- A code or constant literal on the left of `:=` (`'+':=1`) is `E_SYNTAX`:
  the grammar requires a variable reference there.
- Names are case-sensitive and never normalised. Latin `A` and Cyrillic `А` are
  different names; `W_CONFUSABLE` warns when a new implicit scalar looks
  identical to an existing name.

## Machine commands

A machine command is written where a statement can be, in the four-field
form of the M-220 (LS §7.11, `docs/machines.md`):

```
(op, a1, a2, a3)
```

| Field | Role |
|---|---|
| `op` | The operation code, written in octal |
| `a1`, `a2` | Inputs, read in this order before the command acts. A used input may be anything that can stand as an operand on the right of an assignment: a number, a value name, a vector element; not an expression such as `x+71`, `↑x` or `x←3` |
| `a3` | Output, written when the command completes. A used output may be anything that can stand on the left of an assignment |

An unused field is written `0`; anything else there is `M_COMMAND`.
An operation code the machine does not have is `M_COMMAND`. A used
output that is not storage is `E_KIND`. A label on a command is a jump target
only. A label that is used as data, or that stands on numbers only, makes its
statement a data word, not a command; see [Data words](#data-words).

ФЭСМ-3 has two commands.

| Command | Fields | Meaning | Result | Failure |
|---|---|---|---|---|
| `(1, x, 0, r)` | `a1` = `x`. `a2` unused. `a3` = `r` | Sends the character whose Unicode code point is the value of `x` to the printer, encoded as UTF-8 | `r` is 0, or 1 if the printer is known to have failed | `x` is not a Unicode scalar value: `R_BAD_CHARACTER` |
| `(2, 0, 0, r)` | `a1`, `a2` unused. `a3` = `r` | Takes the next character from standard input, decoded from UTF-8 | `r` is its code point, or 1 114 112 at the end of input, 1 114 113 for a byte that is not part of valid UTF-8, 1 114 114 if the input device failed | None: every condition is reported in `r` |

The reader reports the outside world and never ends the program:

| `r` | When |
|---|---|
| 0 … 1 114 111 | A character |
| 1 114 112 | End of input. Every later command gives the same |
| 1 114 113 | A byte that is not part of valid UTF-8 (overlong forms, surrogates and values above U+10FFFF included). One such value per byte; reading continues after it |
| 1 114 114 | The input device failed. Every later command gives the same |

Before it waits for input, the printer transmits what it holds, so that a
prompt without a line break is seen.

The printer is standard output, and it works by lines:

- Characters collect in the printer. Sending a line break (code point 10)
  transmits the line.
- A failure to transmit is therefore learned, at the latest, by the command
  that sends the line break; that command's `r` is 1, and the program goes
  on.
- Once the printer has failed it stays failed: every later command gives
  `r` = 1.
- The printer may transmit earlier than the line break, when its buffer fills.
  A failure is then reported by the command during which it was learned.
- Characters still in the printer when the program ends are transmitted then.
  A failure at that point is a write error on standard output, exit 2.
- Once the printer has failed, the run exits 2 with `epsilon: write error on
  standard output`, whenever the failure was learned and even if the program
  saw it in `r`, handled it and reached `стоп`.
- The behaviour is the same whether the output goes to a terminal, a file or
  a pipe.

The character is sent before the output is written. A command whose output
fails to be located or written, for instance `R_SYLLABLE_INDEX`, has already
printed its character. `--dump` lines come after everything the program
printed, on standard output.

```
начало
    x:=65;
    (1, x, 0, r);
    стоп
конец*
```

```sh
$ ./build/epsilon run --dump r print.eps
Ar=0
```

`check` and `ir` do not run the program and print nothing from it.

## Data words

EPSILON has no declaration that gives a vector initial contents. The authors'
programs keep constant tables in the program text as parenthesised words
under a label and reach them through the label (KR72 pp. 56–61; PR74 p. 426):

```
список сигнал [0×9];
сигнал := ↑СИГНАЛ;
на Д;
СИГНАЛ:
(055, 0450, 4405, 6057);
(063, 0610, 6205, 0054);
Д: a := сигнал[1];
```

On ФЭСМ the program is not in memory (`docs/machines.md`, "Program
representation"), so a parenthesised word is either a command or data, never
both. Which it is follows from how its label is used.

**What is a data word**

- A label is *used as data* when it stands where a value name can: read,
  assigned, or under `↑`.
- A label that is a jump target anywhere in the program stands on a command.
  Using it as data as well is `M_LABEL_AS_DATA`, reported at that use.
- A **data block** begins at a labelled parenthesised statement whose label
  is not a jump target and either is used as data or stands on numbers only
  (so a table that nothing reads is still a table). It runs through the
  parenthesised statements directly after it, labelled or not. It ends at the first statement of any other kind. A
  command written directly after a table is therefore part of the table;
  put another statement between them, an empty one will do (`;;`).
- Every word of a block is data. Every other parenthesised statement is a
  command.
- A jump to a label inside a block is `M_LABEL_AS_DATA`: the case of a word
  that is both data and a command belongs to a machine whose program is in
  memory (KR72 p. 37), which ФЭСМ is not.
- A parenthesised statement of one field that is in no block is `M_COMMAND`.

**The value.** All numbers in a data word are octal, as in both sources.

| Form | Value |
|---|---|
| `(n)` | `n`, at most 45 bits (15 octal digits) |
| `(op, a1, a2, a3)` | `op`·2³⁶ + `a1`·2²⁴ + `a2`·2¹² + `a3`; `op` at most 9 bits, each `a` at most 12, the M-220 layout |

Any other shape, a name in a field, or a digit 8 or 9 is `E_SYNTAX`; a
number too wide for its place is `E_NUM_RANGE`. Spaces inside a number mean
nothing, so `(210 026 222 141 120)` is one word.

**Storage and behaviour**

- The words of a block occupy consecutive cells in source order; blocks
  follow one another in source order, after the stored texts.
- The cells are defined before the first instruction and are ordinary
  writable memory. Writing one changes it for the rest of the run.
- A label `L` reads its whole cell, `L := v` writes it, `↑L` is its cell
  number. A label takes no subscript and cannot itself be a subscript.
- A vector whose head is assigned `↑L` reads the block through its own
  element width, like any other memory.
- Reaching a data block during execution is `R_DATA_EXECUTED`. A program
  jumps over its tables.
- `--dump` does not accept a data label.
- In a needed file the rules are the same, private `ь` labels included. A
  public data label can be used by the file it is in and by the files loaded
  after it; a file loaded earlier that uses the same name as a value clashes
  with it (`E_DUP_NAME`, `docs/program-header.md`, "Names shared between
  files").
- A table whose label nothing reads is data all the same, so a library may
  offer a table that not every program uses. The cost: a mistyped command
  made of numbers only, under a label nothing jumps to, is silently data and
  fails only when reached (`R_DATA_EXECUTED`).

## Source adapter

LS §3.2–3.3 leave the source encoding implementation-defined. Source files are UTF-8.

- Whitespace (space, tab, CR, LF) separates tokens. Inside a name or a number it means nothing; see [Spaces inside names and numbers](#spaces-inside-names-and-numbers). A leading UTF-8 BOM is skipped.
- Letters: Latin `A–Z a–z`, Cyrillic U+0410–U+044F plus `Ё ё`, Greek U+0391–U+03A9 and U+03B1–U+03C9.
- Reserved words (exact lowercase spelling): `начало конец стоп на да слово список константа код процедура замкнутая открытая слов`, plus plural declarators `слова списки константы коды`, which lex to the same token kind as their singular; and their English spellings, see [English spellings](#english-spellings).
- The header words `язык машина описание описания библиотека нужно` and `language machine description descriptions library needs` are not reserved: after `начало` they are ordinary names.
- Invalid UTF-8 anywhere in the source, including inside quoted code names and
  annotations, is `E_BAD_UTF8`.
- ASCII aliases, rejected with `E_ALIAS_IN_STRICT` under `--strict-1972`:

| Canonical | `−` | `×` | `∨` | `⊕` | `←` | `→` | `↑` | `≤` | `≥` | `≠` | `∈` | `∉` |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Alias | `-` | `*` | `\|` | `^` | `<<` | `>>` | `@` | `<=` | `>=` | `!=` | `~` | `!~` |

`*` always lexes as `T_STAR`; the parser accepts it as `×` in expressions and vector declarations unless strict.

### English spellings

The authors' 1973 programs are printed with English keywords (PR74
pp. 426–434; LS Appendix E). Every keyword and header word has an English
spelling beside the Russian one. There is no mode: either spelling is
accepted anywhere.

| Russian | English |
|---|---|
| `начало` | `begin` |
| `конец` | `end` |
| `стоп` | `stop` |
| `на` | `goto` |
| `да` | `yes` |
| `слово`, `слова` | `word` |
| `список`, `списки` | `vector` |
| `список слов` | `vector of words` |
| `константа`, `константы` | `const` |
| `код`, `коды` | `code` |
| `процедура` | `procedure` |
| `замкнутая` | `closed` |
| `открытая` | `open` |

- The English words of the table are reserved in every program, like the
  Russian ones. There are no English plurals, and `proc`, which PR74 prints
  once, is a name.
- `of` and `words` are not reserved. Directly after the English `vector`
  the two words `of words` are the keyword phrase; anywhere else they are
  names. So the first vector declared after `vector` cannot have a name
  beginning `of words`; after `список`, or after a comma, it can.
- A file that mixes the two languages translates, with the warning
  `W_MIXED_KEYWORDS`: once per file, at the first keyword or header word in
  the other language than the file's first. Each needed file is judged on its
  own. Operators do not count.
- The program still ends with `*` after the final `end`.
- Free text may follow an open-procedure header as well as a closed one
  (LS §3.6; PR74 p. 427), in either language.
- The free text after a procedure header ends at the first `начало` or
  `begin`, so that prose cannot contain the word `begin` on its own. Under
  `--strict-1972` only `начало` ends it.
- `--strict-1972` rejects an English keyword with `E_ALIAS_IN_STRICT`.
- Messages name the Russian spelling (`expected 'начало'`).
- Names of machines, features and libraries have one spelling: `ФЭСМ`,
  `Эпсилон-1972`, `строки`, `Катунь`.

A program with ASCII names, the default machine and no library is pure ASCII:

```
begin
    vector a[10*9];
    i := 0;
k:  i := i+1; a[i] := i; i < 10 ? yes k;
    stop
end*
```

### Spaces inside names and numbers

Both historical sources write `S лев`, `id list`, `50 000`. As in ALGOL 60
(Revised Report §2.3), spaces and line breaks inside a name or a number have
no significance. LS §3.2 leaves this to the implementation.

- In the program text, from `начало` on, a name absorbs every name and number
  written directly after it: `id list` is `idlist`, `t 4` is `t4`, `q 9 a` is
  `q9a`.
- Adjacent numbers are one number, their digits written together: `50 000` is
  50000, and `001 010` keeps its leading zeros.
- A number followed by a name stays two tokens, an error as before.
- Quoted codes and strings are not joined.
- **The header is exempt.** `нужно строки` is two words, and a name in the
  header cannot contain spaces.
- Two spellings are one name when they are equal without their spaces. A
  machine's limit on significant characters counts the joined name: on `М220`
  `id list` is `idlis`.
- Messages and `--dump` show the joined name (`idlist`). `--dump "id list"`
  finds it too. `epsilon tokens FILE` shows the tokens before joining;
  `tokens --expanded` shows them joined.
- Allowed under `--strict-1972`: the 1972 manual prints such names.

**A name cannot contain a keyword.** In print the keywords were bold; in plain
text they are reserved words. `код символа`, `длина слова` and `конец строки`
are not names. A syntax error at a keyword directly after a name says so.

**What joining costs.** A missing operator between two names is no longer a
syntax error: `x := a b;` reads the name `ab`. Two warnings cover the likely
slips:

| Code | Fires when |
|---|---|
| `W_JOINED_NAME` | A name written with spaces comes into existence by being read: it is not declared, not a label, and its first use is not the left side of an assignment |
| `W_JOINED_NUMBER` | The digits are not grouped in threes: a group after the first is not exactly three digits, or the first is longer than three |

| Source | `W_JOINED_NAME`? |
|---|---|
| `con 1 : …` and `да con 1` | no: a label |
| `список id 1 […]`, a formal, a procedure name | no: declared |
| `t 4 := 5;`, `S лев := 0;` | no: an assignment |
| `x := t 4;` or `x := a b;` with no such name yet | yes |
| `x := t 4;` where `t4` exists | no |

`50 000`, `10 001 000` and `210 026 222 141 120` are silent; `1 2`, `12 34`
and `1234 567` give `W_JOINED_NUMBER`. Inside a `константа` or `код`
declaration the digits are bits (LS §3.4) and any grouping is silent:
`константа k = 1010 1100`. "New" and "first use" for `W_JOINED_NAME` mean
in the order of the text, so a spaced name read in a procedure body that
is assigned further down warns. Not caught: `t 4` typed for `t + 4`
when `t4` exists, `a b := 1`, and `A[1 234]`.

Joining happens before open procedures are expanded, which has three
consequences:

- A call of an open procedure without parameters must be followed by a
  separator: `m x := 2` is the name `mx`, not a call of `m`.
- Two formals side by side in a body are one name: with formals `f` and `g`,
  `f g := 7` assigns to `fg`, and neither is replaced. In a body `f 1` is the
  name `f1`.
- Tokens that become neighbours only through expansion are not joined.

The letter `x` is a name, never `×`; the ASCII spelling of `×` is `*`.

No extension syntax is accepted unless a feature selects it: no comments, no
nested expressions, no negative literals (LS §3.6, App. A item 5; PE §3). A
double-quoted string lexes as a token so that the header can use one; from
`начало` on it is `E_BAD_CHAR` unless the configuration selects `строки`.

## Diagnostics and exit codes

Every diagnostic carries a stable code: `E_…` core error, `M_…` machine error,
`R_…` runtime failure, `W_…` warning.

```
FILE:LINE:COL: error[E_DUP_NAME]: message
FILE:LINE:COL: note: in expansion of open procedure 'NAME'
```

One note line per open-procedure expansion level, innermost first, for at
most 8 levels; deeper chains end with one line
`FILE:LINE:COL: note: … and N more expansion levels` at the next unprinted
level. A duplicate name whose earlier declaration was copied by an expansion
cites the call of that expansion. LINE and
COL are 1-based; COL counts code points. The first error ends translation.

FILE is the file the position is in: the main file as named on the command
line, or a needed file at the path it was found at. A position inside a needed
file's open procedure, expanded in another file, is in the needed file. A
path inside a message writes each byte that is not valid UTF-8 as `\xHH`;
FILE itself is printed as given.

| Exit | Meaning |
|---|---|
| 0 | `стоп` reached with no printer failure, or the check passed |
| 1 | translation error (core or machine) |
| 2 | runtime failure, or a write error on standard output (`epsilon: write error on standard output` on stderr). A printer failure gives 2 even when the program handled it and reached `стоп` |
| 64 | usage error: unknown subcommand, option, backend or dump name; bad option value; malformed id on the command line; `--need` with `--strict-1972`; unreadable file |

## Historical machines: check only

The machines `М220`, `БЭСМ6` and `Минск22` (`--machine М220`, or `машина М220;`
in the header) enforce the static restrictions below and the core-language
checks with their own word size (which bounds number literals, constants, code
patterns, syllable widths and shift counts). They do not execute: `run` and `ir`
fail with `M_NO_BACKEND`, exit 1, and `--print-config` reports
`backend: (none)`. No historical instruction set, I/O or memory layout is
emulated.

The historical machines do not enforce their source alphabets: every machine
reads source through the source adapter above. For example `Минск22` accepts
Cyrillic names although LS §2.1 lists uppercase Latin letters only for it.

| Machine | Word / arithmetic bits | Significant name length | Closed-procedure formals | Raw machine commands |
|---|---|---|---|---|
| `М220-1` | 45 / 36 | first 5 code points | must be new names, `M_FORMAL` | accepted; their labels may be used as data |
| `БЭСМ6-1` | 48 / 40 | first 6 code points | any kind | accepted; their labels may be used as data |
| `Минск22-1` | 36 / 36 | first 6 code points | any kind | accepted; their labels may be used as data |

These rules describe each machine's EPSILON translator of the time, not its
hardware. Vectors of words and subscript sums are allowed on every machine.
The 1972 manual lacks vectors of words on the M-220 and BESM-6 and subscript
sums on the M-220 (KR72 p. 13); those translators had not implemented them
yet, and the authors' own M-220 programs in [PR74] use both.

Using any other label as data is `M_LABEL_AS_DATA` on every machine.

## What a ФЭСМ backend must provide

A backend for ФЭСМ-3 runs the IR of `docs/ir.md` and gives the results and
failures of this document. It must provide:

- Word memory addressed from 1, with `static_cells` cells present at start,
  then the `ndata` cells of `data` (stored texts, then data words), defined
  and writable, and a growable heap above them,
  limited by `--memory`.
- Per-bit definedness, or an equivalent that gives the same `R_UNINIT` results.
- The operand locating order and the failure codes of `docs/ir.md`.
- The return stack with procedure identity per frame and the abandoning rule
  (`docs/ir.md`, "Abandoning a call").
- The printer: `cmd 1 A #0 -> D` reads `A`, fails with `R_BAD_CHARACTER` if
  it is not a Unicode scalar value, writes it to the output stream as UTF-8,
  transmits at least at code point 10, and writes 1 to `D` if the stream has
  failed, else 0.
- The reader: `cmd 2 #0 #0 -> D` writes to `D` the next character of the
  input stream decoded from UTF-8, or one of the three values of [Machine
  commands](#machine-commands), exactly as given there, after transmitting
  what the printer holds. A `cmd` with any other operation code is malformed IR.
- Lookup of a `--dump` name in `syms`, printing the cell as `NAME=decimal`, or
  `NAME=<undefined>` if no bit of it was written, after everything printed.
- Failure reports at the instruction's `loc`.

The backend interface is `Backend` in `src/backend.h`: a name, the machine
and version it implements (`ФЭСМ`, 2), and a `run` function taking the
`IrProgram`, the run options and an output stream. A backend is registered in
the table in `src/backend.c`; `backend_find` looks it up by machine and name.

## Testing

Unit tests are built with clang and `-fsanitize=address,undefined`
(`TEST_CC ?= clang` in the Makefile; `make test TEST_CC=gcc` works where gcc's
sanitizer runtimes are installed). `make test` also runs the conformance corpus
in `tests/corpus/` against the normal build of `build/epsilon`. Each corpus
case records the KR72 page or LS/PE section it is derived from.
