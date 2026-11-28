# ESEL: the authors' compiler and interpreter

**Status: both programs run on `ФЭСМ-4`; corpus programs
`tests/corpus/pr74/esel-compiler.eps` and `esel-interpreter.eps`.**

Pottosin and Rar close their 1973 paper with two programs written in
EPSILON for a small language, ESEL: a compiler to postfix form (PR74
pp. 426–429) and an interpreter of that form (pp. 429–434). They say the
programs were not debugged (p. 423). The two corpus programs are those
listings, changed only as far as needed to translate and to run one sample
correctly. Every change is listed below.

## Running them

```sh
epsilon run tests/corpus/pr74/esel-compiler.eps < PROGRAM.in > compiled
cat compiled DATA | epsilon run tests/corpus/pr74/esel-interpreter.eps
```

Everything moves through `input` and `output` of `ВводВывод`
(`docs/vvodvyvod.md`), as bytes: each element as the bytes its declared
width needs, the most significant first. None of the four files is text.

| File | Bytes |
|---|---|
| The compiler's input | The ESEL program, two bytes per symbol holding the symbol's ESEL code (`program` has 9-bit elements); at most 100 symbols. Fewer is fine: the compiler stops reading at `end` |
| The compiler's output, the head of the interpreter's input | 300: the record, 90 elements of 15 bits, two bytes each; the identifier list, 10 words of three 15-bit syllables, two bytes a syllable; the constant list, 10 cells, six bytes each |
| The rest of the interpreter's input | Six bytes for each cell that the ESEL program reads with `in` |
| The interpreter's output | Six bytes for each cell written with `out` |

The corpus keeps them as `esel-compiler.in`, `esel-compiler.out`,
`esel-interpreter.in` and `esel-interpreter.out`.

A syntax error in the ESEL program, or a table that is full, ends either
program with a plain `stop`: exit 0 and no output.

## ESEL as the listings define it

An ESEL program is one expression of operands, operators and parentheses,
ending in `end`. There are no spaces. A name is letters and digits, five
significant; a constant is decimal.

| Operator | Code (octal) | Priority | Meaning |
|---|---|---|---|
| `end` | 210 | 0 | Ends the program |
| `;` | 026 | 1 | `a ; b` is `b` |
| `then` | 222 | 2 | `c then L`: jump to `L` if `c` is odd |
| `→` | 141 | 2 | `v → x`: assign |
| `∨` `&` | 120 121 | 3 4 | Bitwise |
| `=` `≠` `>` `≥` `<` `≤` | 025 034 036 117 035 116 | 5 | 1 or 0 |
| `+` `-` | 012 013 | 6 | |
| `×` `/` | 024 014 | 7 | |
| `↑` | 021 | 8 | Power |
| `of` | 341 | 9 | `i of v`: element `i` of vector `v` |
| `elems in` | 345 | 9 | `n elems in v`: declares the vector `v` |
| `out` `in` | 340 337 | 10, prefix | Write or read a scalar or a whole vector |
| `scalar` `label` `goto` `¬` | 234 230 224 123 | 10, prefix | Declare a scalar; mark a label; jump; invert all 45 bits |

`(` is 022 and `)` 023. Digits are 000–011. Letters are 040–114; which
letter has which code the paper does not say, and the sample takes `a` =
040, `b` = 041 and so on.

The sample, with spaces added for reading:

```
scalar n; scalar s; in n; in s;
label l; s + n → s; n - 1 → n; n ≥ 1 then l;
out s; out ((s + 2) × 3);
3 elems in v; in v; 1 of v + 2 of v → 3 of v; out v end
```

With the data 4, 0, 5, 7, 0 it writes 10, 36, 5, 7, 12 (in octal).

## Changes to the printed text

**Spelling, both programs.** `x` between operands is `×`, `ε` is `∈`, `ε̄` is
`∉`, `ϰ` is `κ`. The nine misprints of the corpus errata are fixed (a
missing `?` twice, `succ := 1 ?`, `x = ↑ t4`, `'elem in'`, a missing `;`,
`')'` for `'-'`, `ε` for `ε̄` before `'→'`, `t3 := t3`).

**Names.** `const` and `goto` are keywords here, so the procedures of those
names are `constant` and `jump`.

**Sizes and exchange, ours.** The first line gives the Greek size parameters
values. `input` and `output` take a length, counted in elements, in words
for a vector of words, in cells for an address (`docs/vvodvyvod.md`); every
declaration is as printed. The
compiler also writes the constant list and the interpreter reads it; the
paper passes only the record and the identifier list, and the interpreter
cannot work without the constants. The compiler clears the record, the
identifier list, the identifier register and the constant list before use:
the listing relies on memory being zero, and on ФЭСМ an unassigned cell
cannot be read.

**Compiler.**

| Printed | Here | Why |
|---|---|---|
| `closed proc fetch :` | `closed procedure fetch;` | The keyword has one spelling; a header ends with `;` |
| `'label' = '10011000', 'end' = '10001000'` | No inner quotes | A code is written in bits |
| `oper := oper table; prior := pr table` | `↑oper table`, `↑pr table`, and a `;` after | A label's bare name is its word, `↑` its address (KR72 p. 37) |
| `const id tag := 1` | `const id tag = '1'` | Misprint |
| `code lab tag = 0` | `const lab tag = '1'` | It is used as a value; the interpreter's label tag is 1 |
| `id list [t3, 1]= lab tag; id list [t3, 3]= i - 1` | `:=`, and `j - 1` | Assignments; the interpreter uses the address as a position in the record, where the label's own operand stands |
| `par count ≠ 0 ? yes q9b; stop` | `par count = 0` | As printed, every program stops at its `end` |
| `q12: st count ≤ ϰ ?` | `q12: st count := st count + 1; st count ≤ κ ?` | Nothing else advances the operator stack |
| `begin const id tag := 1; k := 1;` | then `t2 := 0;` | A shorter name kept the tail of the one before |
| `p4: t3 [2] := p6;` | `p4: t3 := 0; t3 [2] := p6;` | `t3` still held the name or constant, too wide for a 15-bit record element (`R_WIDTH_OVERFLOW`) |

**Interpreter.**

| Printed | Here | Why |
|---|---|---|
| `'∨' = 1 010 001` | `1 010 000` | It was the code of `&`; the compiler's table has 120 |
| `t5 ε̄ vect tag` | `t5 ≠ vect tag` | A constant, not a code |
| `q42: … t1 ε̄ ';' ? yes q41` | `t1 ∈ ';'` | As printed, every binary operator but `;` only dropped an operand |
| `t4 := t4a ↑ t4` | A loop that multiplies | EPSILON has no power operator |
| `begin t3 ≠ con tag ?` in `value` | `begin y := 0; t3 ≠ con tag ?` | `y` = 2 from an earlier call made `out` skip a scalar |
| `temp count := temp count - 1` in `prev` | `temp count := t2 - 1` | An operator that leaves its operand on the stack released the same temporary twice (`R_NEGATIVE`) |
| `q2: t1 := record [j];` | then `t1 = 0 ? yes q43;` | The record has no end mark; a zero element is the end |
| | `st count := 0;` on the first line | Silences `W_JOINED_NAME`: the name is first read inside a procedure |

## Defects left as printed

Found by reading, not exercised by the sample:

- A constant 0 is taken for an empty place in the constant list, so the next
  new constant replaces it.
- A prefix operator inside parentheses is rejected: the compiler recognises
  one by priority exactly 10.
- The last place of the identifier register and of the constant list is
  never used.
- A temporary left on the stack as the value of a statement can be
  overwritten by the next one.

## What the translator gained from these listings

Free text after an *open* procedure header (p. 427), English keywords,
spaces inside names and numbers, tables of data words, and the library
`ВводВывод`.
