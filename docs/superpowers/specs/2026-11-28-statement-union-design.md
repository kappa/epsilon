# A smaller statement in the syntax tree

**Status: design, not implemented.**

## Why

The translator's memory is dominated by the syntax tree. A statement
(`Stmt`, `src/ast.h`) is one flat structure of 1,576 bytes that holds the
fields of every kind of statement at once, so `x:=1` and an empty statement
cost as much as a declaration of a 48-syllable word. With the arena keeping
the old copy of every array that grows, a statement costs about 3 KB of
tree, and 100,000 statements take about 475 MB. The limit `E_STATEMENTS`
exists only because of this.

Alex's terms: save the memory, but not at a visible cost in speed. A tagged
union is the shape the statement should have had from the start.

## What was measured first

- **Where the bytes are.** Of the 1,576 bytes, 1,128 are two operands, an
  expression and two more operands (`dst`, `expr`, `lhs`, `rhs`), 196 are
  the 48 syllable widths, the rest is small.
- **A union alone only halves it.** A union is as large as its largest
  variant, an assignment: about 750 bytes.
- **The weight is inside each operand.** A `Primary` is 224 bytes, of which
  176 are room for two subscripts (`IndexExpr idx[2]`), used only by `A[i]`
  and `L[i, j]`.
- **The IR instruction is out of scope.** It has the same inline-subscript
  shape (344 bytes). A throwaway build that moved its subscripts out of
  line (104 bytes) changed five run-time workloads by between −2% and +1%,
  all within noise, and saved 4% of peak memory. Not worth a change to the
  IR. Decided with Alex.

## Goals

- A statement of about 220 bytes, and at most 256.
- No change in what the translator accepts, reports or produces: the same
  diagnostics at the same locations, the same IR for every program.
- Translation no slower.

## Non-goals

- The IR (`src/ir.h`), lowering's output, the VM.
- Statements of different sizes behind pointers. Considered and rejected,
  see "Approaches".
- `Symbol` in `src/sema.h`, which also holds `widths[SYLLABLES_MAX]`. It is
  per declared name, not per statement, and is not the problem measured.
- Arrays that free their old copy when they grow. Alex: fine for now.
- The value of `STATEMENTS_MAX`. It stays 100,000 in this work; whether to
  raise it is a separate decision, to be taken on the memory measured
  afterwards.

## Anti-goal

A wrong-kind access that passes silently. In C nothing stops code from
reading the assignment variant of a jump; today such a read sees zeros,
after this change it would see another kind's bytes. That must be caught
by the test suite, not found later as a wrong program.

## Approaches

| | Bytes per statement | Code touched | Verdict |
|---|---|---|---|
| A. A union inside the statement; statements still stored by value | about 220 | Field accesses in the parser, sema and lowering | **Chosen by Alex** |
| B. The same union, each statement allocated at the size of its kind, arrays of pointers | 70 to 220 | The same, plus every statement array and every loop over one | Rejected: the extra gain is a third of an already small number, for a rewrite of every loop |
| C. No union; the flat structure, with rare parts behind pointers | about 500 | The fewest | Rejected: every statement still carries the operands of an assignment and of a condition |

All three begin with the same step: subscripts out of the operand.

## Design

### Step 1: subscripts out of the operand

`Primary` loses `IndexExpr idx[2]` and gains `IndexExpr *idx`: NULL when
`nidx` is 0, otherwise `nidx` entries in the arena. Its members are
reordered so that `kind` and `nidx` sit together: the operand is then 48
bytes (56 in today's order), an `Expr` about 104, and the statement 224.

Readers already go through `x->idx[i]` with `i < x->nidx`, so their text
does not change; only the parser, which fills them, allocates.

### Step 2: the union

```c
struct Stmt {
    StmtKind kind;
    const char *label, *name;            /* as now: label NULL if none; name per kind */
    SrcLoc loc, label_loc, name_loc;
    union {
        struct { Primary dst; Expr expr; } assign;                         /* ST_ASSIGN */
        struct { Primary lhs, rhs; TokKind relop; } cond;                  /* ST_COND */
        struct { uint64_t value; } constant;                               /* ST_CONST */
        struct { CodeSet set; } code;                                      /* ST_CODE */
        struct { unsigned nwidths; unsigned *widths; Atom length; } decl;  /* ST_WORD, ST_VECTOR, ST_WORDVECTOR */
        struct { Atom *formals; size_t nformals; StmtVec body; } proc;     /* ST_PROC */
        struct { Primary *args; size_t nargs; uint64_t value; TokenVec raw; } call;   /* ST_CALL, ST_MACHINE */
    } u;
};
```

- **The head** keeps what several kinds share: `name` is the declared name,
  the call target or the jump target, exactly as now, and `name_loc` with
  it. `ST_GOTO`, `ST_STOP` and `ST_EMPTY` use the head only.
- **`decl.widths`** points to `nwidths` entries in the arena. The limit of
  `SYLLABLES_MAX` syllables and its diagnostic stay where they are, in the
  parser.
- **`call`** serves both `ST_CALL` and `ST_MACHINE`, which share `args` and
  `nargs` today; `value` is the operation code and `raw` the tokens between
  the parentheses, both for `ST_MACHINE` only.
- **A static assertion** in `src/ast.h` holds `sizeof(Stmt)` to at most 256
  bytes, so a later field cannot quietly undo this.

### What the code requires, found in review

- **A zeroed variant.** The parser starts from `Stmt s = { 0 }` and then
  accumulates: `parse_command` into `value`, `add_width` into `nwidths`,
  `parse_closed` into `body`. With a union `{ 0 }` guarantees only the
  first member, so the variant is zeroed at the place the kind is set. The
  parser already sets the kind before any variant field on every path.
- **One copy by size.** `src/sema.c` copies the widths into the symbol with
  `memcpy(sym->widths, s->widths, sizeof s->widths)`. With a pointer that
  compiles and copies 8 bytes; it becomes `nwidths * sizeof *widths`.
- **No wrong-kind read exists today.** Every read of a statement field in
  sema and lowering is under a `switch` on the kind or a guard that implies
  it, so the checks below should never fire on the present code.
- **Tests.** `tests/test_parser.c` reads variant fields directly and moves
  to the accessors. No other test does.

### Checked access

Each variant is reached through a small inline function in `src/ast.h`
that checks the kind and aborts with a message naming the two kinds:

```c
static inline const Primary *stmt_dst(const Stmt *s);   /* style left to the builder */
```

or one accessor per variant returning a pointer to it. The check is always
on: the tree is not used at run time, and the cost in translation is one
comparison per access. No code outside `src/ast.h` writes `s->u.` directly
for reading. The parser, which builds the statement, sets the kind first
and may then use the same accessors in a non-const form.

### What is left to the builder

- The exact names of the variants and accessors.
- Whether accessors are per field or per variant.
- The order of members inside the head, if a different order packs better.

## How it is verified

1. **Nothing changes in the output.** Before the first edit, save the
   output of `epsilon ir` and of `epsilon check` (standard error included)
   for every program under `tests/corpus/` and `examples/`. After each step
   the saved and the new outputs must be identical. This is a one-off
   check, not a new test in the suite.
2. `make test` and `make lint` pass after each step, with no new
   suppression.
3. **Size.** `sizeof(Stmt)` is at most 256, by the static assertion.
4. **Memory and time.** `check` on a generated program of 100,000
   statements `x:=1;`, and on one of a `список` declaration and 99,999
   statements `а[i]:=а[i+1];` (the declaration counts toward the limit),
   before and after: peak memory and wall time, reported in the commit
   message. Time must not be higher beyond noise.
5. **The anti-goal.** The test harness cannot expect an abort: it has only
   `CHECK` macros and nothing forks. So one test in `tests/test_parser.c`
   forks, reads a variant of the wrong kind in the child, and checks with
   `waitpid` that the child was ended by a signal. POSIX only, as the
   project's conventions allow.

## Commits

Two, each passing on its own: the subscripts, then the union. Then the
sentence in `docs/translator.md` that gives the memory of a statement
("about 4 KB", "half a gigabyte") is corrected to the measured figures, in
the second commit.

## Documents that change

- `docs/translator.md`, "Limits": the figures.
- `AGENTS.md`: nothing; its entry on limits quotes no memory.
- `docs/ir.md`: nothing.
