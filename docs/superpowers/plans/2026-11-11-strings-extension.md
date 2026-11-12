# The `строки` Extension Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A program whose header says `нужно строки;` can write `"…"`; the string is an operand whose value is the address of a stored text holding its characters.

**Architecture:** `строки` is the first row of the built-in feature table. The lexer already produces string tokens; they are now allowed in the program text when the feature is selected. The parser turns one into a new kind of primary and records its text in the program. Lowering lays all texts out in a block of pre-filled cells carried by the IR, between the static cells and the heap, and replaces each string by the immediate address of its text. The VM fills that block before the first instruction.

**Tech Stack:** C11, libc and POSIX; `make`, `make test` (clang, ASan/UBSan), `make lint`.

**Spec:** `docs/strings.md` (the contract) and step 3 of `docs/superpowers/specs/2026-11-11-header-machine-katun-design.md`. Where they disagree the contract wins.

**Depends on:** `docs/superpowers/plans/2026-11-11-program-header.md` (`T_STRING`, `feature_table`, `Config`) and `docs/superpowers/plans/2026-11-11-fesm-2-printer.md` (machine commands; `t_run_out`), both complete and merged.

## As built by the header and ФЭСМ-2 plans

Checked against the code after the header plan, and again after the ФЭСМ-2 plan. Where this differs from a task's text below, this section is right.

- `parse_simple` and the actual parameters of a call decide whether a statement or an actual starts with a primary through `starts_primary` in `src/parser.c`. It must accept `T_STRING` too, or `"а"=x? да М` and `П("а")` cannot parse.
- A string can also be the input of a machine command, so the patching of string operands in Task 2 covers the `a` and `b` operands of `I_CMD` as well as assignments, branches and call moves.
- `AGENTS.md` (State) and the `need.eps` example in `README.md` also say that every `нужно` fails; Task 3 corrects them along with `docs/fesm.md`.
- A `stdout:` line in an `.expect` file always stands for a line ending in a line break; output with no final line break cannot be expressed there.
- A printer failure makes the process exit with status 2 even if the program handled it. A closed pipe no longer kills the process.

- `feature_table` is declared in `src/feature.c` as an array of one placeholder row with a separate `feature_count = 0`. Task 1 replaces the placeholder with the `строки` row and sets the count to 1.
- Existing expectations that break when `строки` becomes real, all to be changed in Task 1: in `tests/test_header.c`, the assertion that `нужно строки` is `E_FEATURE_UNKNOWN` (use `нужно Котунь`) and the assertion `feature_count == 0`; in `tests/test_cli.sh`, the case `two-unknown-needs`, which passes `--need строки --need Котунь` (use two names that stay unknown, such as `Котунь` and `Нигде`, and keep asserting that the first is the one reported).
- `README.md` and `docs/fesm.md` say that every `нужно` fails; Task 3 corrects them.
- A feature's printed id comes from `feature_id()` in `src/feature.[ch]`.
- `t_sel(NULL)` means no machine on the command line.

## Global Constraints

- C11 with libc and POSIX only; no other dependency; no generated code.
- Error codes are API. This plan adds none.
- The feature is `строки`, version 1, an extension, accepted on every machine.
- Without the feature, a complete `"…"` in the program text is `E_BAD_CHAR` at its opening quote; an unclosed one is `E_UNTERMINATED_QUOTE`.
- Single quotes keep their one meaning, code names, with or without the feature.
- **Each string written in the program is its own stored text.** Identical strings are not merged. A string copied by open-procedure expansion is a separate string at each place it lands.
- A stored text is `1 + n` consecutive cells: the length `n`, then one Unicode code point per cell. The cells are defined from the start of the program and are writable.
- Memory order: named storage, call temporaries, stored texts, heap.
- Every program in the existing corpus keeps its result.
- Each task ends with `make`, `make test` and `make lint` passing with no stray output, then one commit.
- Tests are minimal: one behaviour each. Comments only where the code cannot say it.

## Review Focus

1. **Texts and call temporaries share the static region.** A program with strings *and* a closed call of two or more actuals must give each text an address above the temporaries; the first heap list must start above the texts. Test in Task 2.
2. **A string reached through an open procedure**: `открытая процедура м(т); начало x:=т конец; м("а"); м("а")` yields two texts at two addresses. Test in Task 2.
3. **A string where a number is read but an address makes no sense** must still follow the rule, not crash: `x := "а" + 1` is the address plus one; `"а" = "а"? да М` compares two different addresses and does not jump. Test in Task 2.
4. **A string in a place that is not a read operand**: destination, subscript, list length, shift count, `↑"а"`. Each must be the error that place already gives for a number or a non-name. Tests in Task 1.
5. **`--memory` small enough to hold the static cells but not the texts** must be `R_OUT_OF_MEMORY`, not a write outside memory. Test in Task 2.

---

### Task 1: Accept strings in the program text

**Files:**
- Modify: `src/feature.c`, `src/feature.h`, `src/translate.c`, `src/ast.h`, `src/parser.c`, `src/sema.c`
- Test: `tests/test_parser.c`, `tests/test_sema.c`, `tests/test_header.c`

**Interfaces:**
- Produces: `feature_table` = `{ { "строки", 1, FK_EXTENSION } }`; `bool config_has(const Config *, const char *name);`.
- Produces: in `translate.c`, the `T_STRING` rejection applies only when `!config_has(&config, "строки")`.
- Produces, in `src/ast.h`: `PR_STRING` in `PrimKind`; for it `Primary.num` is the string's index in the program. `Program` gains `struct { const char **data; size_t len, cap; } strings;` holding each string's raw UTF-8 text in index order (the order the parser meets them, which is after expansion).
- `parse_primary` accepts `T_STRING` wherever it accepts a number. `check_operand` in sema accepts `PR_STRING` with nothing to check.

- [ ] **Step 1: Write the failing tests.** In `tests/test_header.c` and `tests/test_cli.sh`, change the expectations listed under "As built by the header plan", and add:

```c
TEST(strings_feature) {
    CHECK(feature_count == 1 && strcmp(feature_table[0].name, "строки") == 0);
    CHECK(t_err("нужно строки; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK);
    CHECK(t_err("нужно строки-1; начало стоп конец*", "М220", STAGE_SEMA) == E_OK);
    CHECK(t_err("нужно строки-2; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN);
    CHECK(t_err("нужно Строки; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN && strstr(t_msg(), "did you mean 'строки'"));
}
```

In `tests/test_parser.c` (`PS(body)` is `"нужно строки; начало " body " конец*"`):

```c
TEST(strings) {
    Program *p = t_parse(PS("x:=\"да\"; П(\"\", 5, \"да\"); (1, \"а\", 0, r); \"а\"=x? да М; М: стоп"));
    CHECK(p->strings.len == 5);
    CHECK_STR(p->strings.data[0], "да"); CHECK_STR(p->strings.data[1], ""); CHECK_STR(p->strings.data[4], "а");
    CHECK(p->stmts.data[0].expr.a.kind == PR_STRING && p->stmts.data[0].expr.a.num == 0);
    CHECK(p->stmts.data[1].args[2].kind == PR_STRING && p->stmts.data[1].args[2].num == 2);
    CHECK(t_err(PS("\"а\":=1"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err(PS("список A[4×9]; x:=A[\"а\"]"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err(PS("список A[\"а\"×9]"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err(PS("x:=y←\"а\""), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
}
```

In `tests/test_sema.c`:

```c
TEST(strings) {
    #define SS(body) t_err("нужно строки; начало " body " конец*", "ФЭСМ", STAGE_SEMA)
    CHECK(SS("x:=\"да\"; y:=\"а\"+1; z:=\"а\"←3; стоп") == E_OK);
    CHECK(SS("замкнутая процедура П(а); начало конец; П(\"да\"); стоп") == E_OK);
    CHECK(SS("(1, \"а\", 0, r); стоп") == E_OK);
    CHECK(SS("x:=↑\"а\"; стоп") == E_KIND);
    CHECK(SS("(1, 65, 0, \"а\"); стоп") == E_KIND);
    CHECK(SS("(1, 65, \"а\", r); стоп") == P_MACHINE_COMMAND);
    CHECK(SS("код 'к'=101; x:='к'; стоп") == E_OK);                       /* single quotes unaffected */
    CHECK(t_err("начало x:=\"да\"; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_BAD_CHAR);
    CHECK(t_err("начало x:=\"да; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_UNTERMINATED_QUOTE);
    #undef SS
}
```

- [ ] **Step 2: Run** `make test T=header && make test T=parser && make test T=sema`. Expected: FAIL.

- [ ] **Step 3: Implement.** `lower` does not handle `PR_STRING` yet; make it fail with a clear internal message if it meets one, so that Task 2 has a single place to change.

- [ ] **Step 4: Run** `make && make test && make lint`. Expected: all pass. The corpus program `negative-feature-tests/string-without-extension` still fails with `E_BAD_CHAR`.

- [ ] **Step 5: Commit**

```bash
git add -A
git commit -m "feat: строки extension accepts double-quoted strings as operands"
```

---

### Task 2: Stored texts in the IR and the VM

**Files:**
- Modify: `src/ir.h`, `src/lower.c`, `src/vm.c`
- Test: `tests/test_lower.c`, `tests/test_vm_storage.c`

**Interfaces:**
- Consumes: `Program.strings`, `PR_STRING`.
- Produces, in `IrProgram`:

```c
uint64_t *data; size_t ndata;     /* cells static_cells+1 … static_cells+ndata, defined before the first instruction */
```

- String `i` occupies `1 + n_i` cells of `data`, in index order with no gaps: the count of code points, then the code points. Its address is `static_cells + 1 +` the sum of `1 + n_j` for `j < i`.
- `lower` emits a `PR_STRING` operand as `OPD_IMM` holding that address. `static_cells` is only known once every call has been lowered (call temporaries), so string operands are patched afterwards.
- VM: after putting the static cells in use, puts `ndata` more in use, writes `data` into them and marks every bit defined. The heap starts after them. If they do not fit under the memory limit the run fails with `R_OUT_OF_MEMORY` before the first instruction.
- `ir_print` is unchanged.

- [ ] **Step 1: Write the failing tests.** In `tests/test_lower.c` (`LS(body)` lowers `"нужно строки; начало " body " конец*"`):

```c
TEST(stored_texts) {
    IrProgram *p = LS("x:=\"да\"; y:=\"\"; z:=\"д\"; стоп");
    CHECK(p->static_cells == 3 && p->ndata == 6);
    uint64_t want[6] = { 2, 1076, 1072, 0, 1, 1076 };
    CHECK(memcmp(p->data, want, sizeof want) == 0);
    CHECK(p->instrs[0].a.kind == OPD_IMM && p->instrs[0].a.v == 4);
    CHECK(p->instrs[1].a.v == 7 && p->instrs[2].a.v == 8);
}
TEST(stored_texts_after_temporaries) {
    IrProgram *p = LS("замкнутая процедура П(а,б); начало конец; П(\"я\", 9); стоп");
    CHECK(p->static_cells == 4 && p->ndata == 2);                  /* а, б, two temporaries */
    CHECK(p->instrs[2].op == I_MOVE && p->instrs[2].a.kind == OPD_IMM && p->instrs[2].a.v == 5);
}
TEST(no_strings_no_data) { CHECK(L("x:=1; стоп")->ndata == 0); }
```

(`instrs[2]` in the second test is the first `move` into a temporary, after the `jump` over the body and the `ret`. The second actual is 9 so that it cannot be mistaken for the expected address 5.)

In `tests/test_vm_storage.c` (`RS(body)` is `"нужно строки; начало " body " конец*"`):

```c
TEST(strings_in_memory) {
    CHECK(t_run(RS("список S[0×45]; S:=\"да\"; n:=S[1]; c:=S[2]; d:=S[3]; стоп"), "n,c,d", v) == E_OK);
    CHECK(v[0] == 2 && v[1] == 1076 && v[2] == 1072);
    CHECK(t_run(RS("список S[0×45]; S:=\"\"; n:=S[1]; стоп"), "n", v) == E_OK && v[0] == 0);
    CHECK(t_run(RS("список S[0×45]; S:=\"да\"; S[2]:=33; c:=S[2]; стоп"), "c", v) == E_OK && v[0] == 33);   /* writable */
}
TEST(strings_are_separate) {
    CHECK(t_run(RS("a:=\"я\"; b:=\"я\"; r:=0; a=b? да М; r:=1; М: d:=b−a; стоп"), "r,d", v) == E_OK);
    CHECK(v[0] == 1 && v[1] == 2);
    CHECK(t_run(RS("открытая процедура м(т, к); начало к:=т конец; м(\"я\", a); м(\"я\", b); d:=b−a; стоп"), "d", v) == E_OK);
    CHECK(v[0] == 2);
    CHECK(t_run(RS("a:=\"я\"; b:=\"я\"+1; d:=b−a; стоп"), "d", v) == E_OK && v[0] == 3);
}
TEST(strings_then_heap) {
    CHECK(t_run(RS("t:=\"абв\"; список L[2×45]; L[1]:=7; h:=L; d:=h−t; стоп"), "d", v) == E_OK);
    CHECK(v[0] == 4);                                              /* the list starts right after the 4-cell text */
    VmOpts o = VM_DEFAULTS; o.memory_words = 2;
    CHECK(t_run_with(RS("t:=\"абв\"; стоп"), o, "", v) == R_OUT_OF_MEMORY);
}
```

- [ ] **Step 2: Run** `make test T=lower && make test T=vm_storage`. Expected: FAIL.

- [ ] **Step 3: Implement.**

- [ ] **Step 4: Run** `make && make test && make lint`. Expected: all pass.

- [ ] **Step 5: Commit**

```bash
git add src/ir.h src/lower.c src/vm.c tests/test_lower.c tests/test_vm_storage.c
git commit -m "feat: store string texts in a pre-filled block between static cells and heap"
```

---

### Task 3: Corpus and documents

**Files:**
- Create: `tests/corpus/ext-strings/*.eps` with `.expect`
- Modify: `docs/strings.md`, `docs/ir.md`, `docs/fesm.md`, `docs/program-header.md`, `README.md`, `AGENTS.md`, `docs/README.md`

- [ ] **Step 1: Add the corpus group** `ext-strings`, each with `source: docs/strings.md`:

| File | Source | `args:` | Expect |
|---|---|---|---|
| `read-back` | `нужно строки; начало список S[0×45]; S:="да"; n:=S[1]; c:=S[2]; стоп конец*` | `run --dump n,c` | exit 0, `stdout: n=2`, `stdout: c=1076` |
| `empty` | `нужно строки; начало список S[0×45]; S:=""; n:=S[1]; стоп конец*` | `run --dump n` | exit 0, `stdout: n=0` |
| `separate-texts` | `нужно строки; начало a:="я"; b:="я"; d:=b−a; стоп конец*` | `run --dump d` | exit 0, `stdout: d=2` |
| `print-a-string` | prints `"привет"` with the printer command: a loop over a list `S` whose header is the string's address, sending `S[i]` for `i` from 2 to `S[1]+1`, then code point 10 | `run` | exit 0, `stdout: привет` |
| `codes-unaffected` | `нужно строки; начало код 'к'=101; x:='к'; стоп конец*` | `run --dump x` | exit 0, `stdout: x=5` |
| `as-destination` | `нужно строки; начало "а":=1; стоп конец*` | `check` | exit 1, `stderr: E_SYNTAX` |
| `in-subscript` | `нужно строки; начало список A[4×9]; x:=A["а"]; стоп конец*` | `check` | exit 1, `stderr: E_SYNTAX` |
| `unclosed` | `нужно строки; начало x:="да; стоп конец*` | `check` | exit 1, `stderr: E_UNTERMINATED_QUOTE` |
| `on-check-only-machine` | `машина М220; нужно строки; начало x:="да"; стоп конец*` | `check` | exit 0 |

Write `print-a-string` as a real program; run it and confirm the output before writing its `.expect`.

- [ ] **Step 2: Documents.**
  - `docs/strings.md`: status becomes implemented.
  - `docs/ir.md`: describe `data` and `ndata` beside layouts and code sets; add the data row to the memory model table; note that a string appears in a listing as an immediate address.
  - `docs/fesm.md`: the Memory row gains the stored texts between the call temporaries and the heap.
  - `docs/program-header.md`: `строки` now exists; update the status line.
  - `README.md`: one example of a header with `нужно строки`.
  - `AGENTS.md`: State; "Things that will surprise you" (each string is its own text; texts are writable memory); "Adding things" (a built-in feature is a row in `feature_table`).
  - `docs/README.md`: statuses, and this plan as a record.

- [ ] **Step 3: Run** `make && make test && make lint`. Expected: all pass.

- [ ] **Step 4: Commit**

```bash
git add -A
git commit -m "test, docs: строки corpus group and documents"
```
