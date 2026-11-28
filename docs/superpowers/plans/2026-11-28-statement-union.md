# A Smaller Statement Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** `Stmt` in the syntax tree shrinks from 1,576 bytes to at most 256, with no change in what the translator accepts, reports or produces.

**Architecture:** Two steps. First the two inline subscripts of `Primary` move behind a pointer. Then `Stmt` becomes a common head plus a union of seven variants, each read through a macro that checks the kind and aborts on a mismatch.

**Tech Stack:** C11, the project's arena, `make test` (clang with ASan/UBSan), `make lint`.

**Spec:** `docs/superpowers/specs/2026-11-28-statement-union-design.md`

## Global Constraints

- No change to `src/ir.h`, `src/lower.h`, the VM, or any `.expect` file.
- The output of `epsilon ir` and `epsilon check` (standard error included) for every program under `tests/corpus/` and `examples/` is identical before and after each task.
- `make test` and `make lint` exit 0 after each task, with no new suppression.
- `sizeof(Stmt) <= 256`, held by a `_Static_assert` in `src/ast.h`.
- `STATEMENTS_MAX` stays 100000.
- Work on `main`. Commit messages carry no attribution trailers.
- Always check the exit status of `make test` and `make lint`, not their text.

## Review Focus

- A statement kind whose variant the parser forgets to zero: garbage in `nwidths`, `value` or `body`. Pinned by the snapshot comparison and by ASan/UBSan in `make test`.
- `memcpy` of the widths by `sizeof` of what is now a pointer (`src/sema.c`). Pinned by the corpus programs with words and vectors of words, and by the snapshot.
- A subscripted operand copied by value and then outliving the arena block of its subscripts: none can, the arena lives for the whole translation.
- A wrong-kind read. Pinned by the fork test in Task 2.
- Translation time going up. Measured in Task 2, Step 7.

---

### Task 0: Baseline

**Files:** none in the repository; the scratchpad only.

- [ ] **Step 1: Save the outputs.** For every `*.eps` and `*.эпс` under `tests/corpus/` and `examples/`, save `epsilon ir FILE` and `epsilon check FILE`, standard output, standard error and exit status together, into `SCRATCH/base/`. Use the `args:` line of the `.expect` file only for `--machine`, `--need`, `--library-path` and `--strict-1972`, so that each program is translated the way the corpus translates it.
- [ ] **Step 2: Save the measurements.** Peak memory and wall time of `epsilon check` on two generated programs: 100,000 statements `x:=1;`, and a `список а[10×9];` followed by 99,999 statements `а[i]:=а[i+1];`. Best of three.

### Task 1: Subscripts out of the operand

**Files:**
- Modify: `src/ast.h` (`Primary`)
- Modify: `src/parser.c` (where `x.idx[x.nidx++]` is filled)
- Modify: tests that build a `Primary` by hand, if any

**Interfaces:**
- Produces: `typedef struct { PrimKind kind; unsigned nidx; uint64_t num; const char *name; IndexExpr *idx; SrcLoc loc; } Primary;` with `idx` NULL when `nidx` is 0, else `nidx` entries in the arena. `sizeof(Primary) == 48`.

- [ ] **Step 1:** Add `_Static_assert(sizeof(Primary) <= 48, …)` to `src/ast.h`. Run `make`. Expected: the build fails on the assertion.
- [ ] **Step 2:** Change `Primary` as above. In the parser, parse the subscripts into a local `IndexExpr two[2]` and copy `nidx` of them into the arena.
- [ ] **Step 3:** `make && make test && make lint`, exit 0 each. Compare the outputs with `SCRATCH/base/`. Expected: identical.
- [ ] **Step 4: Commit** `refactor: the subscripts of an operand are out of line`.

### Task 2: The union

**Files:**
- Modify: `src/ast.h` (`Stmt`, the variant types, the access macros)
- Modify: `src/parser.c`, `src/sema.c`, `src/lower.c` (every read and write of a variant field)
- Modify: `tests/test_parser.c`, `tests/helpers.c` (variant fields read directly)
- Modify: `docs/translator.md` (the memory figures under "Limits")

**Interfaces:**
- Produces, in `src/ast.h`:

```c
typedef struct { Primary dst; Expr expr; } StmtAssign;                          /* ST_ASSIGN */
typedef struct { Primary lhs, rhs; TokKind relop; } StmtCond;                   /* ST_COND */
typedef struct { uint64_t value; } StmtConst;                                   /* ST_CONST */
typedef struct { CodeSet set; } StmtCode;                                       /* ST_CODE */
typedef struct { unsigned nwidths; unsigned *widths; Atom length; } StmtDecl;   /* ST_WORD, ST_VECTOR, ST_WORDVECTOR */
typedef struct { Atom *formals; size_t nformals; StmtVec body; } StmtProc;      /* ST_PROC */
typedef struct { Primary *args; size_t nargs; uint64_t value; TokenVec raw; } StmtCall;   /* ST_CALL, ST_MACHINE */
struct Stmt {
    StmtKind kind; const char *label, *name; SrcLoc loc, label_loc, name_loc;
    union { StmtAssign assign; StmtCond cond; StmtConst constant; StmtCode code;
            StmtDecl decl; StmtProc proc; StmtCall call; } u;
};
_Noreturn void ast_wrong_kind(StmtKind got, unsigned wanted);   /* defined in src/parser.c: prints both and aborts */
#define as_assign(s) …   /* each: checks (s)->kind, then gives &(s)->u.<variant>, const if s is */
#define as_cond(s) …
#define as_const(s) …
#define as_code(s) …
#define as_decl(s) …
#define as_proc(s) …
#define as_call(s) …
```

- `decl.widths` holds `nwidths` entries in the arena; the parser collects them in a local array of `SYLLABLES_MAX` and copies.
- No file other than `src/ast.h` contains the text `->u.` or `.u.` applied to a statement.

- [ ] **Step 1: Write the failing test** in `tests/test_parser.c`:

```c
TEST(wrong_kind_aborts) {
    Stmt s = { .kind = ST_GOTO };
    pid_t child = fork();
    CHECK(child >= 0);
    if (child == 0) { fclose(stderr); (void)as_assign(&s)->dst.kind; _exit(0); }
    int status = 0;
    CHECK(waitpid(child, &status, 0) == child && WIFSIGNALED(status));
}
```

with `_POSIX_C_SOURCE`, `<sys/wait.h>` and `<unistd.h>`, and its `RUN` line. Also `_Static_assert(sizeof(Stmt) <= 256, …)` in `src/ast.h`.
- [ ] **Step 2:** `make test T=parser`. Expected: does not compile (`as_assign` unknown) and the assertion fails.
- [ ] **Step 3:** Change `Stmt`, add the types, macros and `ast_wrong_kind`.
- [ ] **Step 4:** Rewrite every access in the parser, sema and lowering. In the parser, zero the variant where the kind is set: `*as_assign(s) = (StmtAssign){ 0 }` and so on. In `src/sema.c`, the `memcpy` of the widths copies `nwidths * sizeof *widths`.
- [ ] **Step 5:** Rewrite the accesses in `tests/test_parser.c` and `tests/helpers.c`.
- [ ] **Step 6:** `make && make test && make lint`, exit 0 each. `grep -n -- '->u\.\|\.u\.' src/*.c tests/*.c` shows nothing. Compare the outputs with `SCRATCH/base/`. Expected: identical.
- [ ] **Step 7:** Repeat the measurements of Task 0, Step 2. Expected: memory down, time not up beyond noise.
- [ ] **Step 8:** Correct the figures in `docs/translator.md`, "Limits".
- [ ] **Step 9: Commit** `refactor: a statement is a head and a union of its kinds`, with the measurements in the message.
