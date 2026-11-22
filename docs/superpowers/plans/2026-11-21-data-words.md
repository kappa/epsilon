# Data Words on ФЭСМ Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** On `ФЭСМ`, parenthesised words under a label that is used as data become writable memory cells, read through the label and addressed with `↑`.

**Architecture:** The parser keeps the raw tokens of every parenthesised statement. Sema, after its normal walk, knows which labels were used as data, groups the words into data blocks and computes their values. Lowering puts the words in `IrProgram.data` after the stored texts and emits one trap at the start of each block. The VM needs no new instruction.

**Tech Stack:** C11, libc, POSIX. `make`, `make test`, `make lint`.

**Spec:** `docs/superpowers/specs/2026-11-21-data-words-design.md`

**Depends on:** `2026-11-21-spaces-in-names-and-numbers.md` and `2026-11-21-english-keywords.md`, which are done first: a spaced number in a data word arrives as one `T_NUMBER`, and the PR74 extract keeps its English keywords.

## Global Constraints

- Read `AGENTS.md` first. A task is done when `make`, `make test` and `make lint` pass with no warnings.
- Write the failing test first. Tests assert on error code, location or dumped values, never on message text.
- Only `ФЭСМ` (a machine with a defined command set) changes. `М220`, `БЭСМ6`, `Минск22` behave exactly as before.
- Every existing test and corpus program keeps passing unchanged. In particular a four-field command still fails with the codes it fails with today.
- All numbers in a data word are octal. `(n)`: at most 45 bits. `(op, a1, a2, a3)`: value `op`·2³⁶ + `a1`·2²⁴ + `a2`·2¹² + `a3`, `op` ≤ 0777, each `a` ≤ 07777.
- Vocabulary: *data word*, *data block*, *vector*, *syllable*, *declaration*. Never "list" or "field" for `список`/`слог`.
- Do not edit the LS or PE files. Do not commit unless the task step says so; commit messages carry no attribution trailers.
- Comments only where the code cannot say it.

## Review Focus

- A data block inside a closed-procedure body: same rules, cells laid out in source order with all others.
- A data label in a needed file, plain and `ь`-private: readable from where the name is visible, private otherwise.
- Falling into a block that is the last thing before `конец*`: `R_DATA_EXECUTED`, not `R_FELL_OFF_END`.
- `--memory` too small for texts plus data words: `R_OUT_OF_MEMORY` before the first instruction.
- A label used as data on `М220`: accepted for a command's label, `M_LABEL_AS_DATA` otherwise, as today.

Each has a test in the task named below.

---

### Task 1: Recognise data blocks (parser and sema)

**Files:**
- Modify: `src/ast.h`, `src/parser.c`, `src/sema.h`, `src/sema.c`
- Test: `tests/test_parser.c`, `tests/test_sema.c`

**Interfaces:**
- Produces, in `src/ast.h`: on a defined-set machine `Stmt.raw` always holds the tokens between the parentheses. A statement of four fields is also parsed as a command as today (`value`, `args`, `nargs == 3`). A statement of one field has `nargs == 0`. Any other field count is `E_SYNTAX`, as today.
- Produces, in `src/sema.h`:
  ```c
  typedef struct { const Stmt *stmt; uint64_t value; bool first; } DataWord;  /* first: begins a block */
  /* in Sema: */ DataWord *words; size_t nwords;      /* source order */
  /* in Symbol: */ uint32_t data;                     /* SY_LABEL: 1 + index into Sema.words; 0 if not a data label */
  ```
  Every word of every block is in `words`, labelled or not; a labelled one has its symbol's `data` set.

- [ ] **Step 1: Failing tests** in `tests/test_sema.c`, `TEST(data_words)`, with `S(src, machine)` as the file already uses it (`PO` is ФЭСМ):

```c
CHECK(S("на M; T:(7); (10); M: x:=T", PO) == E_OK);
CHECK(S("на M; T:(055,0450,4405,6057); M: x:=↑T", PO) == E_OK);
CHECK(S("на M; T:(7); M: T:=5", PO) == E_OK);                         /* assigned */
CHECK(S("на M; T:(7); U:(10); M: x:=U", PO) == M_COMMAND);            /* T is before the block: a command */
CHECK(S("на M; T:(7); U:(10); M: x:=T; на U", PO) == M_LABEL_AS_DATA);/* jump into a block */
CHECK(S("T: x:=1; y:=T", PO) == M_LABEL_AS_DATA);                     /* not a parenthesised word */
CHECK(S("на M; T:(8); M: x:=T", PO) == E_SYNTAX);                     /* not octal */
CHECK(S("на M; T:(1000000000000000); M: x:=T", PO) == E_NUM_RANGE);   /* 46 bits */
CHECK(S("на M; T:(1000,0,0,0); M: x:=T", PO) == E_NUM_RANGE);         /* op over 9 bits */
CHECK(S("на M; T:(1,10000,0,0); M: x:=T", PO) == E_NUM_RANGE);        /* a1 over 12 bits */
CHECK(S("на M; T:(1,x,0,0); M: y:=T", PO) == E_SYNTAX);               /* a name in a data word */
CHECK(S("на M; T:(7); M: x:=T[1]", PO) == E_KIND);                    /* no subscript */
CHECK(S("(7)", PO) == M_COMMAND);                                     /* one field, not data */
CHECK(S("на M; T:(1,65,0,0); M: x:=T", PO) == E_OK);                  /* looks like the printer; is data */
CHECK(S("замкнутая процедура П; начало на M; T:(7); M: x:=T конец; П", PO) == E_OK);
CHECK(S("Мa:(50,2500,0,0); Мa:=Мa+1", "М220") == E_OK);               /* unchanged, KR72 p. 37 */
CHECK(S("T: x:=1; y:=T", "М220") == M_LABEL_AS_DATA);                 /* unchanged */
```

Add one more check that reads `Sema.words` after a successful translation of `на M; T:(055,0450,4405,6057); (7); M: x:=T` and asserts `nwords == 2`, `words[0].value == 055ULL<<36 | 0450ULL<<24 | 04405ULL<<12 | 06057`, `words[0].first`, `words[1].value == 7`, `!words[1].first`. Use whatever access to the `Sema` the existing tests in this file use; if none exists, add a helper beside `t_parse` in `tests/helpers.[ch]`.

In `tests/test_parser.c`: a one-field statement parses on ФЭСМ (`t_parse` returns non-NULL for `(7); стоп`), and `(1,2)` and `(1,2,3,4,5)` are still `E_SYNTAX`.

- [ ] **Step 2:** Run `make test T=sema` and `make test T=parser`; the new checks fail.

- [ ] **Step 3: Parser.** In `parse_machine` for a defined set: record `raw` as `parse_raw_command` does, then parse the fields from the same tokens by count as the Interfaces block says.

- [ ] **Step 4: Sema.** Label use is known only after the whole program is walked, so:
  - `value_name` no longer fails for a label on an `ST_MACHINE` statement of a defined-set machine; it marks the label as used as data. `ST_GOTO`/`ST_COND` mark their target as jumped to.
  - `check_stmt` no longer checks an `ST_MACHINE` statement on a defined set. A pass after `check_stmts`, over every statement list including procedure bodies, forms the blocks (spec, "What is a data word"), fills `Sema.words`, and runs `check_command` on every other parenthesised statement (`nargs == 0` there is `M_COMMAND`).
  - A data word's value comes from `raw`: one or four `T_NUMBER` tokens separated by commas, read as octal. Anything else is `E_SYNTAX`; too wide is `E_NUM_RANGE`. Report at the offending token.
  - A data label has no subscripts (`max_subscripts` gives 0, so the existing `E_KIND` fires).

- [ ] **Step 5:** `make && make test && make lint` pass.

- [ ] **Step 6: Commit** `feat: recognise data words on ФЭСМ`.

---

### Task 2: Store, read, write and trap (lowering and VM)

**Files:**
- Modify: `src/diag.h`, `src/lower.c`, `src/vm.c` (message text only), `docs/ir.md`
- Test: `tests/test_lower.c`, `tests/test_vm_storage.c`

**Interfaces:**
- Consumes: `Sema.words`, `Symbol.data` from Task 1.
- Produces: data word `i` (0-based) is at cell `static_cells + 1 + T + i`, where `T` is the number of cells of stored texts; `IrProgram.ndata` counts texts and data words. A data label as an operand is that cell (`OPD_CELL`); `↑L` is the immediate cell number. The first word of each block lowers to `I_TRAP` with `R_DATA_EXECUTED`; the other words lower to nothing. New code `R_DATA_EXECUTED` in `ERR_CODES`.

- [ ] **Step 1: Failing tests** in `tests/test_vm_storage.c`, `TEST(data_words)`, each a whole program for `t_run`:

```c
uint64_t v[4];
/* read, address, M-220 packing */
CHECK(t_run("начало на M; T:(055,0450,4405,6057); (7); M: x:=T; a:=↑T; стоп конец*", "x,a", v) == E_OK
      && v[0] == (055ULL<<36 | 0450ULL<<24 | 04405ULL<<12 | 06057));
/* a vector over a block: 9-bit elements, five per word, from the high end (PR74 p. 426) */
CHECK(t_run("начало на M; T:(210026222141120); (121025034036117); M: список О[1×9]; О:=↑T;"
            " a:=О[1]; b:=О[5]; c:=О[6]; стоп конец*", "a,b,c", v) == E_OK
      && v[0] == 0210 && v[1] == 0120 && v[2] == 0121);
/* writable, through the label and through a vector */
CHECK(t_run("начало на M; T:(7); M: T:=T+1; список О[1×45]; О:=↑T; О[1]:=О[1]+1; x:=T; стоп конец*", "x", v) == E_OK && v[0] == 9);
/* two blocks are consecutive cells in source order */
CHECK(t_run("начало на M; T:(1); M: на N; U:(2); N: a:=↑T; b:=↑U; стоп конец*", "a,b", v) == E_OK && v[1] == v[0] + 1);
/* texts first, then data words */
CHECK(t_run("нужно строки; начало на M; T:(1); M: s:=\"аб\"; a:=↑T; стоп конец*", "s,a", v) == E_OK && v[1] == v[0] + 3);
/* executing data */
CHECK(t_run("начало T:(7); x:=T; стоп конец*", "", v) == R_DATA_EXECUTED);
CHECK(t_run("начало x:=T; T:(7) конец*", "", v) == R_DATA_EXECUTED);            /* not R_FELL_OFF_END */
/* inside a closed procedure */
CHECK(t_run("начало замкнутая процедура П; начало на M; T:(5); M: x:=T конец; П; стоп конец*", "x", v) == E_OK && v[0] == 5);
/* memory too small for the data area */
CHECK(t_run_with("начало на M; T:(1); (2); (3); M: x:=T; стоп конец*", (VmOpts){ .memory = 2 }, "", v) == R_OUT_OF_MEMORY);
```

Adjust the `VmOpts` initialiser to the fields the struct really has (copy an existing memory-limit test in the file). If the fourth check's `--dump` of `a`/`b` needs `x` defined, keep it as written: both are assigned.

In `tests/test_needed.c` (uses `tests/lib/c`): add a needed file `tests/lib/c/Табл.eps` with a public data label `Табл` and a private one `ьтабл`, a public closed procedure returning the private word, and check that the program reads `Табл` and the procedure's result, and that the program's own `x:=ьтабл` is not the library's word (it is a new scalar: reading it is the usual undefined-read failure).

In `tests/test_lower.c`: the IR listing of `начало на M; T:(7); M: x:=T; стоп конец*` has a trap line for `R_DATA_EXECUTED` where the block stands and a move from the data cell; pin it the way neighbouring tests pin listings.

- [ ] **Step 2:** `make test T=vm_storage`, `T=lower`, `T=needed`; the new checks fail.

- [ ] **Step 3: Lowering.** Extend `lay_out_texts` (rename it to say it lays out the whole data area) to append the values of `Sema.words` after the texts. Make a data label resolve to its cell wherever a value name's address is taken, and `ST_MACHINE` with a data word emit the trap or nothing. `IrSym` is not extended: `--dump` does not accept a data label.

- [ ] **Step 4: VM.** No behaviour change. The message for a data area that does not fit says "stored texts and data words".

- [ ] **Step 5: `docs/ir.md`.** The memory table row and the `data`, `ndata` row say: stored texts, then data words in source order. Note the trap at the start of a block.

- [ ] **Step 6:** `make && make test && make lint` pass.

- [ ] **Step 7: Commit** `feat: data words in ФЭСМ memory`.

---

### Task 3: Corpus and documents

**Files:**
- Create: `tests/corpus/kr72/message-table.eps` + `.expect`; `tests/corpus/pr74/operator-tables.eps` + `.expect`; `tests/corpus/machine-fesm/data-word-executed.eps` + `.expect`; `tests/corpus/machine-fesm/data-word-jump.eps` + `.expect`
- Modify: `docs/machines.md`, `docs/fesm.md`, `docs/upstream.md`, `docs/README.md` if it lists corpus groups, `AGENTS.md`

**Interfaces:**
- Consumes: the behaviour of Tasks 1 and 2.

- [ ] **Step 1: Corpus programs.** Each `.eps` is the historical fragment with only the lines needed to run it added.
  - `kr72/message-table`: `source: KR72 pp. 56, 61`. `список сигнал[0×9]; сигнал := ↑СИГНАЛ;`, the first three words of the printed table after `СИГНАЛ:` (`(055, 0450, 4405, 6057); (063, 0610, 6205, 0054); (072, 0510, 1706, 1050);`), a jump over them, then read `сигнал[1]`, `сигнал[5]`, `сигнал[6]` into scalars. Expect `--dump` values 055, 0057 (the low 9 bits of the first word), 063, in decimal.
  - `pr74/operator-tables`: `source: PR74 p. 426`. As printed, English keywords and spaced numbers included: `vector oper [1 × 9], prior [1 × 9];`, `goto start;`, the ten table words under `oper table :` and `pr table :`, then `start : oper := ↑oper table; prior := ↑pr table;` (the `↑` added; `×` for the transcription's `x`). Read `oper[1]`, `oper[25]`, `prior[6]`; then the source's `prior[k] := prior[k] + 10` for `k = 6` and read it again. Words: `oper table`: `(210 026 222 141 120)`, `(121 025 034 036 117)`, `(035 116 012 013 024)`, `(014 021 341 345 340)`, `(337 234 230 224 123)`; `pr table`: `(000 001 002 002 003)`, `(004 005 005 005 005)`, `(005 005 006 006 007)`, `(007 010 011 011 012)`, `(012 012 012 012 012)`. Compute the expected values by hand from the 9-bit groups and confirm them with the translator.
  - `machine-fesm/data-word-executed`: `stderr: R_DATA_EXECUTED`, `exit: 2`.
  - `machine-fesm/data-word-jump`: `stderr: M_LABEL_AS_DATA`, `exit: 1`.

- [ ] **Step 2:** `make test` passes with the new programs.

- [ ] **Step 3: `docs/machines.md`.** A fifth part of a machine, **Program representation**: *outside memory* (`ФЭСМ-2`: commands are not data; data words are) or *in memory* (the historical machines). Update "A command is not data" to point at it. State that a machine with its whole program in memory, self-modifiable, is planned as a separate machine (KR72 p. 37).

- [ ] **Step 4: `docs/fesm.md`.** Replace the "Labels as data" row; add a section "Data words" with the rules of the spec's Design section (what is a data word, values, storage, `R_DATA_EXECUTED`); update the Memory row (texts, then data words) and the backend contract paragraph that describes `data`.

- [ ] **Step 5: `docs/upstream.md`.** A row in "Where this project differs": PE §2 leaves program-resident data undecided ("Writability and encoded instruction-data behavior: TBD"); here data words on `ФЭСМ` are writable memory and never executed.

- [ ] **Step 6: `AGENTS.md`.** State section (data words; corpus count from `tests/run_corpus.sh` output; groups `kr72` and `pr74` in the tests table); a "Things that will surprise you" entry (a parenthesised word is a command or data depending on how its label is used, decided after the whole program is read); `R_DATA_EXECUTED`.

- [ ] **Step 7:** `make && make test && make lint` pass.

- [ ] **Step 8: Commit** `docs: data words; corpus extracts from KR72 and PR74`.
