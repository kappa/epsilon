# The intermediate representation

The IR is the program a backend receives. It is produced by lowering
(`src/lower.c`) from a checked program and defined in `src/ir.h`. The built-in
VM (`src/vm.c`) is the only backend today and is the reference for the
behaviour described here; a new backend (JavaScript, LLVM, …) must reproduce it.

```
source → lexer → open-procedure expansion → parser → sema → lowering → IrProgram → backend
```

Print the instructions of a program with:

```
epsilon ir FILE
```

The IR exists only in memory and as this listing. There is no serialised
format and no IR parser, and nothing about it is stable across versions yet.

## Example

```
начало
    i:=0;
    s:=0;
М1: i:=i+1;
    s:=s+i;
    i<10? да М1;
    стоп
конец*
```

```
0000 move @1 <- #0
0001 move @2 <- #0
0002 bin @1 <- @1 + #1
0003 bin @2 <- @2 + @1
0004 br @1 < #10 ->0002
0005 stop
0006 trap R_FELL_OFF_END
```

`i` is cell 1 and `s` is cell 2. The label `М1` became instruction index 2.

## Design

- **Flat.** A program is one array of instructions. Control flow is by
  instruction index; there are no basic blocks, no nesting and no label names.
- **Memory-to-memory.** There are no registers and no expression temporaries.
  Each EPSILON assignment has at most one operator (LS §4), so each one lowers
  to exactly one instruction whose operands name storage directly.
- **Rich operands.** Syllable selection, vector subscripting and subscript
  arithmetic live inside the operand, not in separate instructions.
- **Unsigned words.** Every value is an unsigned integer of at most
  `word_bits` bits, held in a `uint64_t`.
- **Self-contained.** An `IrProgram` holds no pointer into the tokens, the AST
  or the symbol table. Names survive only in the `syms` table (for `--dump`
  and messages) and source positions only in each instruction's `loc`.
- **Explicit failure.** Every case the language leaves undefined is a coded
  runtime failure (`R_…`), never truncation, wrap-around or zero-fill.

Open procedures do not exist in the IR: they are expanded as token text before
parsing. Constants and simple codes do not exist either: they are folded into
immediates.

## Memory model

Memory is an array of words addressed from 1. Address 0 is never valid.

| Cells | Contents |
|---|---|
| 1 … `static_cells` | Named storage, one cell per scalar, word, vector head and closed-procedure formal, in textual order of first appearance (destination before right-hand side). `static_cells` = `nsyms` |
| `static_cells`+1 … `static_cells`+`ndata` | Stored texts, then data words, then the cells of addressed numbers, constants and codes: the contents of `data`, defined before the first instruction and writable |
| `static_cells`+`ndata`+1 … | Heap. Bump-allocated by `alloc`, never freed |

A vector head is an ordinary cell holding the address of the vector's first
heap cell (or 0 for a vector that needed no cells). Heads can be read,
assigned and passed like any other value.

Each cell also carries a mask of the bits that have been written; see
[Uninitialised storage](#uninitialised-storage).

## The program container

`IrProgram` in `src/ir.h`:

| Field | Meaning |
|---|---|
| `machine_id` | Id of the machine the program was lowered for, e.g. `ФЭСМ-4` |
| `features`, `nfeatures` | Ids (`name-version`) of the built-in features the main file's configuration selected, in the order first named. Needed files are not recorded, nor the features they select for their own text |
| `word_bits` | Word size in bits (45) |
| `arith_bits` | Operands and results of `+ - × /` must fit in this many bits (36) |
| `instrs`, `ninstrs` | The instructions. Execution starts at index 0. The last one is always `trap R_FELL_OFF_END` |
| `layouts`, `nlayouts` | Syllable layouts, one per word and per vector of words, in declaration order |
| `codesets`, `ncodesets` | One entry per `код` declaration, in declaration order |
| `syms`, `nsyms` | Named storage in address order: `syms[i].addr == i+1`. `name` is the name as written, cut to the machine's significant characters. `hidden` is true for a private name (beginning `ь` or `Ь`) of a needed file: `--dump` skips such entries, so it names only the main file's private names and the global ones |
| `procs`, `nprocs` | Body range of each closed procedure, in ascending `entry` order |
| `static_cells` | Number of static cells, all of them named storage |
| `data`, `ndata` | The stored texts of all strings, laid out from cell `static_cells`+1, in the order the strings occur in the program after splicing and expansion, so the texts of needed files come first; then the data words (`docs/fesm.md`, "Data words"), one cell each, in source order; then one cell for each distinct value whose address the program takes with `↑` of a number, a constant or a code, in order of first use. Empty when the program has none of the three |
| `exps`, `nexps` | Open-procedure expansion table, indexed by `loc.exp`, for "expanded from" notes on runtime failures. The VM backend currently takes these from the `Diag` instead |

**Comments.** `epsilon ir` adds what a reader needs to find their way.
Everything from a `;` to the end of a line is a comment and no part of the
instruction; instruction numbers do not count comment lines.

```
; ВводВывод.eps
0000 move @1 <- #0  ; @1 СВВ
…
; program.eps
0273 move @73 <- #0  ; @73 сумма
0275 call ->0006  ; ьВвСимв
0276 move @75 <- @6  ; @75 знак
```

- **A line `; FILE`** stands where the code of each file begins. Needed
  files come first, in the order they were loaded, under their file names
  alone; the program is last, under the path it was given as. The
  instructions of an open procedure or of a construct belong to the file
  that called it, so a library's open procedure used by the program does
  not interrupt the program's part.
- **`; @N name`** follows an instruction that mentions the cell of a named
  scalar, word or vector head for the first time in the listing. A name
  written with spaces is shown joined.
- **`; name`** follows a `call`: the closed procedure called.

`epsilon ir --lines FILE` shows each source line in place of the file
lines: a line
`; PATH:LINE` stands before the first instruction of each run that comes
from one line of one file. Needed files appear under their own paths.
The instructions of an open procedure stand under the line of its body,
followed by where it was called: `; lib/ВводВывод.eps:36 from
program.eps:9`. A call inside another open procedure adds a further
`from`, innermost first. A construct such as `ВВОД (v, n)` is shown the
same way.

`epsilon ir` prints only `instrs`. Layouts, code sets, stored texts, data words, symbols
and procedure ranges are not shown.

### Layout

```c
typedef struct { unsigned nsyllables; uint8_t shift[48], width[48]; } Layout;
```

Syllables are numbered from 1 and packed from the high end of the word.
Syllable `f` occupies `width[f-1]` bits whose lowest bit is at position `shift[f-1]`
(bit 0 is the least significant). For `слово A[3:6:13:20]` under a 45-bit
word: widths 3, 6, 13, 20 and shifts 42, 36, 23, 3. The low 3 bits belong to
no syllable.

### Code set

```c
typedef struct { unsigned nbits; uint64_t mask, lo, hi; } IrCodeSet;
```

A value `v` belongs to the set iff `v < 2^nbits` and
`lo ≤ (v & mask) ≤ hi`. A simple code (one value) also has an entry, although
as an operand it is lowered to the immediate `lo`.

### Procedure range

```c
typedef struct { uint32_t entry, end; const char *name; } IrProc;
```

`entry` is the first instruction of the body and `end` is the index of its
`ret`. Ranges of nested declarations nest. They are needed for
[abandoning calls](#closed-procedures).

## Operands

```c
typedef struct { bool is_cell; uint64_t v; } IxAtom;
typedef struct { IxAtom a, b; char op; } Index;        /* op: 0, '+' or '-' */
typedef struct { OpdKind kind; uint64_t v; uint32_t layout; Index ix, ix2; } Operand;
```

| Kind | Listing | Source form | Denotes |
|---|---|---|---|
| `OPD_IMM` | `#5` | number, constant, simple code | The value `v`. Never a destination |
| `OPD_CELL` | `@3` | scalar, word, vector head | The whole cell at static address `v` |
| `OPD_SYLLABLE` | `@1.s[4]` | `A[4]` on a word | Syllable `ix` of the cell at `v`, by `layouts[layout]` |
| `OPD_ELEM` | `@1[2]:9` | `A[2]` on a vector | Element `ix` of the packed vector whose head is cell `v`; `layout` holds the element width in bits (printed after the colon) |
| `OPD_WCELL` | `@4[2]` | `W[2]` on a vector of words | Whole word number `ix` of the vector whose head is cell `v` |
| `OPD_WSYLLABLE` | `@4[2].s[1]` | `W[2,1]` | Syllable `ix2` of word `ix` of the vector whose head is cell `v`, by `layouts[layout]` |
| `OPD_NONE` | | | Unused operand slot |

`v` is always a static address fixed at translation time (or the immediate
value). Heap addresses appear only at run time, inside vector heads.

### Indexes

An `Index` is one atom, or two atoms joined by `+` or `-`. An atom is a
literal (`7`) or a static cell whose contents are read (`@3`). The listing
prints them without spaces: `@1[@3+1]:9`, `@4[2].s[@6-1]`.

- Index atoms are whole-word reads and fail with `R_UNINIT` like any other.
- `a - b` with `a < b` fails with `R_NEGATIVE`.
- `a + b` is **not** checked against the arithmetic range; an oversized result
  is caught by the address check.

### Locating an operand

For a storage operand the VM computes a *place*: a cell, plus a bit range for
partial operands. The steps run in this order, and the first failure wins.

1. `OPD_ELEM`, `OPD_WCELL`, `OPD_WSYLLABLE`: read the head cell `v`
   (`R_UNINIT` if never assigned) giving `h`.
2. Same kinds: evaluate `ix` to the element number `k`; 0 fails with
   `R_INDEX_ZERO`.
3. `OPD_SYLLABLE`, `OPD_WSYLLABLE`: evaluate the syllable number; outside
   1…`nsyllables` fails with `R_SYLLABLE_INDEX`.
4. Compute the cell:
   - `OPD_CELL`, `OPD_SYLLABLE`: `v`.
   - `OPD_WCELL`, `OPD_WSYLLABLE`: `h + k - 1`.
   - `OPD_ELEM` with width `w` and `per = ⌊word_bits / w⌋` elements per cell:
     cell `h + ⌊(k-1) / per⌋`, bit range of width `w` at shift
     `word_bits - ((k-1) mod per + 1) × w`. Element 1 sits in the highest bits.
5. The cell must lie in 1…heap top, else `R_BAD_ADDRESS`.

There is no per-vector bounds check: a head is just an address, so an element
number past the end of a vector reads or writes whatever cell follows.

### Reading and writing

- **Whole-cell write** (`OPD_CELL`, `OPD_WCELL`): stores the value and marks
  all `word_bits` bits defined. No range check is made; every value an
  instruction can produce already fits the word.
- **Partial write** (`OPD_SYLLABLE`, `OPD_WSYLLABLE`, `OPD_ELEM`): a value that does
  not fit the bit range fails with `R_WIDTH_OVERFLOW`. Otherwise only those
  bits change and only they become defined.
- Reads follow the definedness rule below.

### Uninitialised storage

- A read **narrower than the word** fails with `R_UNINIT` unless every bit of
  its range has been written.
- A **full-word read** fails with `R_UNINIT` unless at least one bit of the
  cell has been written, and sees unwritten bits as zero. This covers
  `OPD_CELL`, `OPD_WCELL`, and any partial operand whose width equals
  `word_bits`.

## Instructions

```c
typedef struct {
    IrOp op; char sub;
    Operand dst, a, b;
    uint32_t target, aux;
    SrcLoc loc;
} Instr;
```

`loc` is the source position of the statement (line, column, expansion index,
file) and is where a runtime failure in that instruction is reported. `file`
is an index into the translation's list of files, 0 for the main file and
then the needed files in the order loading reached them. The IR holds no
table of file names: a backend reports a position through the `Diag` of the
translation, as it does expansion notes.

Operands are read in the order `a`, `b`; the destination is located and
written last. A failure leaves the destination untouched.

| Op | Listing | Effect | Failures beyond operand access |
|---|---|---|---|
| `I_MOVE` | `move D <- A` | `D := A` | |
| `I_BIN` | `bin D <- A s B` | `D := A s B`; `sub` is one of `+ - * / & \| ^` | see below |
| `I_SHL` | `shl D <- A B` | `D := (A << B)` truncated to the word | `R_SHIFT_COUNT` |
| `I_SHR` | `shr D <- A B` | `D := A >> B` | `R_SHIFT_COUNT` |
| `I_ADDR` | `addr D <- A` | `D :=` address of `A` | |
| `I_ALLOC` | `alloc D <- A w` | Allocate a vector of `A` elements; `aux` = element width `w`, or 0 for a vector of words; `D` is the head cell | `R_OUT_OF_MEMORY` |
| `I_JUMP` | `jump ->T` | Go to instruction `target` | |
| `I_BR` | `br A r B ->T` | Go to `target` if `A r B`, else fall through; `sub` is `<`, `>`, `=`, `n` (≠), `l` (≤) or `g` (≥) | |
| `I_BR_IN` | `br_in A c ->T`, `br_in A !c ->T` | Go to `target` if `A` is in `codesets[aux]`; with `sub == 'n'` (printed `!`), if it is not | |
| `I_CALL` | `call ->T` | Push the return address; go to `target`, which is a procedure `entry` | `R_CALL_DEPTH` |
| `I_RET` | `ret` | Pop the return address and go there | `R_RETURN_WITHOUT_CALL` |
| `I_STOP` | `stop` | End the run successfully | |
| `I_TRAP` | `trap CODE` | Fail with the error code in `aux` | always |
| `I_CMD` | `cmd OP A B -> D` | A machine command with operation code `aux`, which the listing prints in decimal while source writes it in octal: inputs `a`, `b` (an unused input is `#0`), output `dst` (unused: `OPD_NONE`, printed `_`). The IR gives it no meaning; the machine's backends do | defined by the machine |

Details:

- **`bin` arithmetic (`+ - * /`).** Both operands and the result must be
  ≤ 2^`arith_bits` - 1, else `R_ARITH_RANGE`. `a - b` with `a < b` is
  `R_NEGATIVE`. Division by zero is `R_DIV_ZERO`; otherwise the quotient is
  truncated.
- **`bin` bitwise (`& | ^`).** Operate on the full word with no range check.
- **Shifts.** The count is an operand, read after `A`. A count above `word_bits`
  is `R_SHIFT_COUNT`; a count equal to it gives 0. Bits shifted out are dropped
  and zeros enter. No arithmetic range check.
- **Comparisons.** Unsigned, on the full word.
- **`addr`.** For `OPD_CELL` and `OPD_SYLLABLE` the result is the static address
  `v`, with no access at all. For `OPD_ELEM`, `OPD_WCELL` and `OPD_WSYLLABLE` it
  is the cell found by the locating steps above, including their failures; a
  syllable or element address is the address of the cell containing it. The
  addressed contents need not be defined.
- **`alloc`.** Reads the length `A`. The vector needs `A` cells if `w` is 0 and
  `⌈A / ⌊word_bits / w⌋⌉` cells otherwise. If that is 0, the head is set
  to 0. Otherwise that many fresh, undefined cells are taken from the heap top
  and the head is set to the address of the first. Executing the same
  `alloc` again allocates again; the old cells are not reclaimed. Exceeding
  the memory limit is `R_OUT_OF_MEMORY`.
- **`cmd`.** Its operands are located and accessed like any other, `a`, then
  `b`, then `dst`; what the command does between reading and writing is the
  machine's. A machine's commands and their failures are in the machine's
  document, for ФЭСМ `docs/fesm.md`.
- **`trap`.** Lowering emits `trap R_FELL_OFF_END` as the last instruction,
  so that reaching `конец` without `стоп` is a failure, and one
  `trap R_DATA_EXECUTED` where each data block stands, so that running into
  data is a failure. The words of a block produce no other instruction; a
  data label as an operand is the cell `@N` of its word.

Each executed instruction is one step for `--max-steps` (`R_STEP_LIMIT`).

## How source lowers

| Source | IR |
|---|---|
| `x := a` | `move` |
| `x := a op b` | `bin` |
| `x := a ← n`, `x := a → n` | `shl`, `shr` |
| `x := ↑a` | `addr`; for a number, a constant or a code, `move` of the immediate address of its cell in `data` |
| `на М` | `jump` |
| `a rel b ? да М` | `br` |
| `a ∈ 'к' ? да М`, `a ∉ 'к' ? да М` | `br_in` |
| `стоп` | `stop` |
| `список A[n×w]` | `alloc @A <- n w` |
| `список слов W[n×f1:f2…]` | `alloc @W <- n 0`, plus a layout |
| `слово A[f1:f2…]` | nothing; one static cell and a layout |
| `константа`, `код` | nothing; folded into immediates and the code-set table |
| label | nothing; resolved to the index of the next emitted instruction |
| closed-procedure declaration | `jump` over the body, the body, `ret` |
| closed call | `move`s into the formals, then `call` |
| raw machine command, on a machine with a defined set | `cmd` |
| string `"…"` (with `строки`), as an operand | the immediate address of its stored text, `#A`; its text goes into `data` |

A vector declaration is an executable instruction at the place where it is
written. Declarations of words, constants and codes emit nothing.

Lowering fails with `M_NO_BACKEND` for a check-only machine (`М220`, `БЭСМ6`,
`Минск22`), so those never produce IR, and an opaque command never reaches
it. On a machine with a defined set, sema has already rejected any command
outside the set.

### Machine command

```
начало
    x:=65;
    (1, x, 1, r);
    стоп
конец*
```

```
0000 move @1 <- #65
0001 cmd 1 @1 #0 -> @2
0002 stop
0003 trap R_FELL_OFF_END
```

Cells: `x`=1, `r`=2. On ФЭСМ-4 this prints `A` and sets `r` to 0.

### String

```
нужно строки;
начало
    x:="да";
    y:="";
    стоп
конец*
```

```
0000 move @1 <- #3
0001 move @2 <- #6
0002 stop
0003 trap R_FELL_OFF_END
```

Cells: `x`=1, `y`=2, so `static_cells` is 2. `data` holds 2, 1076, 1072
(the text of `"да"`, cells 3…5) and 0 (the text of `""`, cell 6), and the
heap starts at cell 7. In the listing a string is only its address: the
characters are not shown. Each string has its own text, so two equal
strings are two different immediates.

### Storage operands

```
начало
    код 'пм'=10**;
    список A[n×9]; A[k+1]:=7;
    список слов W[3×5:40]; W[2]:=0; W[2,1]:=31; x:=W[2,i-1];
    y:=x←3; p:=↑W[2];
    x∉'пм'? да Д;
Д:  стоп
конец*
```

```
0000 alloc @1 <- @2 9
0001 move @1[@3+1]:9 <- #7
0002 alloc @4 <- #3 0
0003 move @4[2] <- #0
0004 move @4[2].s[1] <- #31
0005 move @5 <- @4[2].s[@6-1]
0006 shl @7 <- @5 #3
0007 addr @8 <- @4[2]
0008 br_in @5 !0 ->0009
0009 stop
0010 trap R_FELL_OFF_END
```

Cells: `A`=1, `n`=2, `k`=3, `W`=4, `x`=5, `i`=6, `y`=7, `p`=8.

## Closed procedures

A closed procedure has no stack frame for data. Its formals are ordinary
static cells, shared by every call, and a call copies the actuals into them.
Results come back through the same cells or any other storage.

```
начало
    замкнутая процедура НОД(a,b);
    начало
    Ц:  a=b? да Выход;
        a>b? да М;
        b:=b-a; на Ц;
    М:  a:=a-b; на Ц;
    Выход:
    конец;
    НОД(48,18); r:=a; стоп
конец*
```

```
0000 jump ->0008
0001 br @1 = @2 ->0007
0002 br @1 > @2 ->0005
0003 bin @2 <- @2 - @1
0004 jump ->0001
0005 bin @1 <- @1 - @2
0006 jump ->0001
0007 ret
0008 move @1 <- #48
0009 move @2 <- #18
0010 call ->0001
0011 move @3 <- @1
0012 stop
0013 trap R_FELL_OFF_END
```

Cells: `a`=1, `b`=2, `r`=3. `procs` = `{entry 1, end 7}`.

- **Declaration.** The body is emitted in place, preceded by a `jump` to the
  instruction after its `ret`, so that control reaching the declaration
  skips it.
- **Call.** One `move formal <- actual` per actual, in order, then `call`
  ([SYS72] §1.6.5.3). An actual that names an earlier formal of the same
  procedure therefore sees the value just assigned: after `П(q, p)` on formals
  `p`, `q` both hold the old `q`.
- **Return stack.** `call` pushes the index of the following instruction
  together with the called procedure. The stack holds at most 1024 frames;
  one more is `R_CALL_DEPTH`.
- **`ret` with an empty stack** (the body was entered by a jump, not a call)
  is `R_RETURN_WITHOUT_CALL`.
- **Recursion** is allowed by the IR, but because formals are static a
  recursive call overwrites the caller's formals.

### Abandoning a call

LS §7.8 lets a `на` or a condition transfer control out of a procedure body.
Such a transfer ends the call. On every taken `jump`, `br` or `br_in`:

> while the return stack is not empty and the target is outside
> `[entry, end]` of the procedure in its top frame, pop that frame.

Then control goes to the target. A jump within the body, or from a nested call
back into an enclosing body, pops nothing or only the inner frames. `call` and
`ret` never apply this rule. Every backend must implement it; without it a
loop that leaves a procedure by `на` grows the stack without bound.

## What a backend must provide

The IR document is not the whole contract for a backend. A backend implements
one machine, and the machine's document says what it must provide: its
command set, its execution policy and its failures. For ФЭСМ it is
"What a ФЭСМ backend must provide" in `docs/fesm.md`.

## Malformed IR

Lowering only ever produces well-formed IR, and the VM treats anything else
as an internal error: it prints `epsilon: vm: malformed IR: …` and aborts.
The conditions it checks are an empty program, control leaving the
instruction array, an unknown opcode or operator, an immediate or empty
operand used as storage, a layout or code-set index out of range, an element
width of 0 or above the word size, a `call` whose target is not a
procedure `entry`, and a `cmd` whose operation code the machine does not
have.

## Listing grammar

```
line     = index SP instr
index    = 4 decimal digits (more if the program is longer)
instr    = "move"  SP opd " <- " opd
         | "addr"  SP opd " <- " opd
         | "bin"   SP opd " <- " opd SP binop SP opd
         | "shl"   SP opd " <- " opd SP opd
         | "shr"   SP opd " <- " opd SP opd
         | "alloc" SP opd " <- " opd SP width
         | "jump"  SP target
         | "call"  SP target
         | "br"    SP opd SP relop SP opd SP target
         | "br_in" SP opd SP ["!"] codeset SP target
         | "ret" | "stop"
         | "trap"  SP ERRCODE
         | "cmd"   SP number SP opd SP opd " -> " (opd | "_")
target   = "->" index
opd      = "#" number
         | "@" address
         | "@" address ".s[" ix "]"
         | "@" address "[" ix "]:" width
         | "@" address "[" ix "]"
         | "@" address "[" ix "].s[" ix "]"
ix       = atom [("+" | "-") atom]
atom     = number | "@" address
binop    = "+" | "-" | "*" | "/" | "&" | "|" | "^"
relop    = "<" | ">" | "=" | "n" | "l" | "g"
```

All numbers are decimal.
