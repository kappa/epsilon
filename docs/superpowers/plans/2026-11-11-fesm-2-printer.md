# ФЭСМ-2 and the Printer Command Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The machine ФЭСМ gets version 2, whose one machine command, `(1, x, 0, r)`, sends a character to the printer; any ФЭСМ program can print with it.

**Architecture:** A machine's command set becomes none, opaque or defined. A defined command is parsed into its operation code and three fields, checked in sema, lowered to one generic IR instruction (`cmd`), and given meaning only by the VM, which is registered as the backend of ФЭСМ-2. Whether a machine can run is derived from the backend registry.

**Tech Stack:** C11, libc and POSIX; `make`, `make test` (clang, ASan/UBSan), `make lint`.

**Spec:** `docs/machines.md` (the contract) and step 2 of `docs/superpowers/specs/2026-11-11-header-machine-katun-design.md`. Where they disagree the contract wins.

**Depends on:** `docs/superpowers/plans/2026-11-11-program-header.md`, complete and merged. Its interfaces (`Profile.name/version/id`, `Selection`, `Config`, `translate`, `--machine`) are used below as that plan defines them.

## As built by the header plan

Checked against the code after the header plan was finished. Where this differs from a task's text below, this section is right.

- `Profile` fields are declared `name, id` and then `version`.
- `ФЭСМ-1` and the old flags appear in: `tests/test_base.c` (which also asserts the fields `executable` and `machine_commands` that Task 1 removes), `tests/test_header.c`, `tests/test_cli.sh`, `tests/corpus/header/full.eps`, `README.md` and `docs/fesm.md`. No `.expect` file contains `ФЭСМ-1`. Task 1 updates all of these that are code or tests; the two documents are updated in Task 5.
- `print_config` in `src/main.c` reads `machine->executable`, and `main.c` resolves the backend before the file is read. Task 1 changes both: the backend is found after the configuration is resolved, and `Config.has_backend` must be set before `translate` returns at `STAGE_HEADER`, so that `--print-config` can print `backend: (none)`.
- `id_parse` produces ids with a zero location; an error at line 0 prints as `command line: …`.
- A feature's printed id comes from `feature_id()` in `src/feature.[ch]`.
- A file with tokens but no `начало` fails with `E_SYNTAX` before the header is resolved.
- Test helpers: `t_sel(NULL)` means no machine on the command line; `t_err(src, machine, upto)` passes the machine as a command-line selection.

## Global Constraints

- C11 with libc and POSIX only; no other dependency; no generated code.
- Error codes are API. Add `R_BAD_CHARACTER`; rename or reuse none.
- ФЭСМ-2 **replaces** ФЭСМ-1. `машина ФЭСМ-1` becomes an unknown version. No earlier version is kept.
- The command form is `(op, a1, a2, a3)`: `op` written in octal; `a1`, `a2` inputs read in that order; `a3` the output. An unused field is written `0`.
- A command is not data on ФЭСМ: a label on one is a jump target only.
- The IR gives `cmd` no meaning; only a backend does. Each backend implements exactly one machine version.
- The historical machines keep their opaque sets: balanced parentheses and nothing else is checked.
- Every program in the existing corpus keeps its result.
- Each task ends with `make`, `make test` and `make lint` passing with no stray output, then one commit.
- Tests are minimal: one behaviour each. Comments only where the code cannot say it.

## Review Focus

1. **A printer failure must reach the program, not end it.** With standard output on a full device, the command that sends the line break stores 1 in `r` and the program continues. Test in Task 4 (CLI, `/dev/full`).
2. **Values that are not characters**: 0xD800–0xDFFF and anything above 0x10FFFF must be `R_BAD_CHARACTER`, not garbage bytes. Tests in Task 4.
3. **`--dump` after printed output**: the dump lines come after everything the program printed, on the same stream. Corpus program in Task 4.
4. **`--backend` when the machine comes from the header**: `машина М220;` with `run` must be `P_NO_BACKEND`, and `--backend vm` on an `М220` program a usage error, even though the flag is parsed before the file is read. Tests in Task 1.
5. **An existing historical program with a command** (`Ма:(50,2500,0,0); Ма:=Ма+a` under `М220`) must still check. Test in Task 2.

---

### Task 1: Command sets, version 2, and backends that name a machine

No command works yet; this task changes the tables and how "can run" is decided.

**Files:**
- Modify: `src/profile.h`, `src/profile.c`, `src/backend.h`, `src/backend.c`, `src/feature.h`, `src/translate.c`, `src/lower.c`, `src/sema.c`, `src/main.c`, tests and `.expect` files that print `ФЭСМ-1`
- Test: `tests/test_base.c`, `tests/test_cli.sh`

**Interfaces:**
- Produces, in `src/profile.h` (replacing the fields `machine_commands` and `executable`):

```c
typedef enum { CS_NONE, CS_OPAQUE, CS_DEFINED } CommandSetKind;
typedef struct { unsigned op; bool a1, a2, a3; } Command;      /* which fields the command uses */
typedef struct { CommandSetKind kind; const Command *cmds; size_t ncmds; } CommandSet;
/* in Profile: */ CommandSet commands;
const Command *command_find(const Profile *, unsigned op);     /* NULL unless the set is defined and has op */
```

- Table: `ФЭСМ` version 2, `{ CS_DEFINED, { { 1, true, false, true } } }`; `М220`, `БЭСМ6`, `Минск22` version 1, `CS_OPAQUE`.
- Produces, in `src/backend.h`:

```c
typedef struct { const char *name; const char *machine; unsigned machine_version;
                 int (*run)(const IrProgram *, const RunOpts *, FILE *out, Diag *); } Backend;
const Backend *backend_find(const Profile *machine, const char *name);   /* name NULL = the machine's default; NULL if none */
```

- The VM backend is `{ "vm", "ФЭСМ", 2, … }`.
- `Config` gains `bool has_backend`, set in `translate.c` from `backend_find(config.machine, NULL)`. `lower` fails with `P_NO_BACKEND` when it is false.
- `main.c`: `Args.backend` is NULL unless `--backend` was given. After the configuration is resolved, an unknown `--backend`, or one that does not implement the resolved machine, is a usage error (exit 64). `check` and `tokens` ignore the backend.
- In `sema.c` the "label of a machine command may be data" allowance applies when `commands.kind == CS_OPAQUE`.

- [ ] **Step 1: Write the failing tests.** In `tests/test_base.c`, extend `profiles`:

```c
    CHECK(profile_find("ФЭСМ")->version == 2 && profile_find("ФЭСМ")->commands.kind == CS_DEFINED);
    CHECK(command_find(profile_find("ФЭСМ"), 1) && !command_find(profile_find("ФЭСМ"), 2));
    CHECK(profile_find("М220")->commands.kind == CS_OPAQUE && !command_find(profile_find("М220"), 1));
    CHECK(backend_find(profile_find("ФЭСМ"), NULL) && backend_find(profile_find("ФЭСМ"), "vm"));
    CHECK(!backend_find(profile_find("М220"), NULL) && !backend_find(profile_find("ФЭСМ"), "js"));
```

In `tests/test_cli.sh` (`$m220` is a temporary file holding `машина М220; начало стоп конец*`):

| Name | Exit | Command | Also check |
|---|---|---|---|
| `print-config` | 0 | `--print-config` | `machine: ФЭСМ-2 (default)` |
| `old-version` | 1 | `check --machine ФЭСМ-1 $sum` | stderr has `E_FEATURE_UNKNOWN` |
| `header-machine-no-backend` | 1 | `run $m220` | stderr has `P_NO_BACKEND` |
| `backend-wrong-machine` | 64 | `run --backend vm $m220` | |
| `backend-unknown` | 64 | `run --backend js $sum` | |
| `check-needs-no-backend` | 0 | `check $m220` | |

- [ ] **Step 2: Run** `make test`. Expected: FAIL (does not build).

- [ ] **Step 3: Implement.** Update every test and `.expect` that mentions `ФЭСМ-1` (the corpus program `header/full` uses `машина ФЭСМ-2`; `header/unknown-version` stays `ФЭСМ-9`).

- [ ] **Step 4: Run** `make && make test && make lint`. Expected: all pass.

- [ ] **Step 5: Commit**

```bash
git add -A
git commit -m "refactor: machine command sets, ФЭСМ-2, and backends that name their machine"
```

---

### Task 2: Parse and check a defined command

**Files:**
- Modify: `src/ast.h`, `src/parser.c`, `src/sema.c`
- Test: `tests/test_parser.c`, `tests/test_sema.c`

**Interfaces:**
- Consumes: `Profile.commands`, `command_find`.
- Produces: for a machine whose set is `CS_DEFINED`, an `ST_MACHINE` statement has `value` = the operation code, `args` = the three fields (`nargs == 3`), and an empty `raw`. For `CS_OPAQUE` it has `raw` as today and `nargs == 0`. For `CS_NONE` the parser keeps `raw` and sema rejects it as today.

Parser, defined set, `( op , f , f , f )`:

- `op` must be a `T_NUMBER` whose digits are all `0`–`7`; its value is read in base 8. Otherwise `E_SYNTAX` at it.
- Each field is `parse_primary`. Fewer or more than three fields: `E_SYNTAX`.

Sema, defined set, in this order:

1. `command_find` fails: `P_MACHINE_COMMAND` at the statement.
2. For `a1`, `a2`, `a3` in that order: if the command does not use the field, it must be the number 0, else `P_MACHINE_COMMAND` at the field. If it uses `a1`/`a2`: `check_operand`, as for the right-hand side of an assignment. If it uses `a3`: it must be a `PR_REF` (else `E_KIND` at the field) and is checked as the destination of an assignment is, creating a scalar if the name is new.

- [ ] **Step 1: Write the failing tests.** In `tests/test_parser.c`:

```c
TEST(machine_command_fields) {
    Program *p = t_parse(P("(1, x, 0, r); (12, A[i+1], 7, W[2,1])"));
    Stmt *s = p->stmts.data;
    CHECK(s[0].kind == ST_MACHINE && s[0].value == 1 && s[0].nargs == 3 && s[0].raw.len == 0);
    CHECK(s[0].args[0].kind == PR_REF && s[0].args[1].kind == PR_NUM && s[0].args[1].num == 0);
    CHECK(s[1].value == 10 && s[1].args[0].nidx == 1 && s[1].args[2].nidx == 2);          /* 12 octal */
    CHECK(t_err(P("(8, x, 0, r)"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err(P("(x, x, 0, r)"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err(P("(1, x, 0)"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err(P("(1, x, 0, r, 0)"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err(P("(1, x, 0, r"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
}
```

In `tests/test_sema.c`:

```c
TEST(machine_command_checks) {
    CHECK(S("x:=65; (1, x, 0, r); y:=r", PO) == E_OK);
    CHECK(S("(1, 65, 0, r)", PO) == E_OK);
    CHECK(S("список A[4×9]; A[1]:=65; (1, A[1], 0, A[2])", PO) == E_OK);
    CHECK(S("(2, 65, 0, r)", PO) == P_MACHINE_COMMAND);
    CHECK(S("(50, 2500, 0, 0)", PO) == P_MACHINE_COMMAND);
    CHECK(S("(1, 65, 5, r)", PO) == P_MACHINE_COMMAND);
    CHECK(S("(1, 65, x, r)", PO) == P_MACHINE_COMMAND);
    CHECK(S("(1, 65, 0, 0)", PO) == E_KIND);
    CHECK(S("константа N=5; (1, 65, 0, N)", PO) == E_KIND);
    CHECK(S("замкнутая процедура П; начало конец; (1, П, 0, r)", PO) == E_KIND);
    CHECK(S("М: (1, 65, 0, r); y:=М", PO) == P_LABEL_AS_DATA);
    CHECK(S("М: (1, 65, 0, r); на М", PO) == E_OK);
}
TEST(opaque_commands_unchanged) {
    CHECK(S("Ма:(50,2500,0,0); Ма:=Ма+a", "М220") == E_OK);            /* KR72 p. 37 */
    CHECK(S("(anything at all (nested))", "М220") == E_OK);
}
```

- [ ] **Step 2: Run** `make test T=parser && make test T=sema`. Expected: FAIL.

- [ ] **Step 3: Implement.** `lower` still rejects every `ST_MACHINE` with `P_MACHINE_COMMAND`; Task 3 changes that.

- [ ] **Step 4: Run** `make && make test && make lint`. Expected: all pass. The corpus program `profile-portable-45/machine-command` still fails with `P_MACHINE_COMMAND`.

- [ ] **Step 5: Commit**

```bash
git add src/ast.h src/parser.c src/sema.c tests/test_parser.c tests/test_sema.c
git commit -m "feat: parse and check the commands of a machine with a defined set"
```

---

### Task 3: The `cmd` instruction

**Files:**
- Modify: `src/ir.h`, `src/ir.c`, `src/lower.c`
- Test: `tests/test_lower.c`

**Interfaces:**
- Produces: `I_CMD` in `IrOp` (after `I_TRAP`). `aux` = operation code; `a`, `b` = the inputs; `dst` = the output. An unused input is `OPD_IMM` 0; an unused output is `OPD_NONE`.
- Produces: `ir_print` line `cmd OP A B -> D`, `OP` in decimal, an `OPD_NONE` output printed `_`.
- `lower`: an `ST_MACHINE` with `nargs == 3` becomes one `I_CMD` at the statement's location. One with `raw` still fails with `P_MACHINE_COMMAND`.

- [ ] **Step 1: Write the failing test** in `tests/test_lower.c`:

```c
TEST(machine_command) {
    IrProgram *p = L("x:=65; (1, x, 0, r); стоп");
    CHECK(p->instrs[1].op == I_CMD && p->instrs[1].aux == 1);
    CHECK(p->instrs[1].a.kind == OPD_CELL && p->instrs[1].b.kind == OPD_IMM && p->instrs[1].b.v == 0);
    CHECK(p->instrs[1].dst.kind == OPD_CELL && p->instrs[1].dst.v == 2);
    char buf[3][64] = {{0}}; FILE *f = tmpfile(); if (!f) { T_FAIL("tmpfile failed"); return; }
    ir_print(p, f); rewind(f);
    for (int i = 0; i < 3; i++) if (!fgets(buf[i], sizeof buf[i], f)) buf[i][0] = 0;
    fclose(f);
    CHECK_STR(buf[1], "0001 cmd 1 @1 #0 -> @2\n");
}
```

The existing test `machine_command_not_lowered` patched the old `machine_commands` flag, which no longer exists. Replace it with:

```c
TEST(opaque_command_not_lowered) {
    CHECK(t_err(P("(50,2500,0,0); стоп"), "М220", STAGE_LOWER) == P_NO_BACKEND);
}
```

- [ ] **Step 2: Run** `make test T=lower`. Expected: FAIL.

- [ ] **Step 3: Implement.**

- [ ] **Step 4: Run** `make && make test && make lint`. Expected: all pass.

- [ ] **Step 5: Commit**

```bash
git add src/ir.h src/ir.c src/lower.c tests/test_lower.c
git commit -m "feat: lower a machine command to one generic IR instruction"
```

---

### Task 4: The printer in the VM

**Files:**
- Modify: `src/vm.h`, `src/vm.c`, `src/backend.c`, `src/diag.h`, `tests/helpers.h`, `tests/helpers.c`, `tests/test_cli.sh`
- Create: corpus programs in `tests/corpus/profile-portable-45/`
- Test: `tests/test_vm.c`

**Interfaces:**
- Produces: `R_BAD_CHARACTER` in `ERR_CODES`, after `R_STEP_LIMIT`.
- Produces: `VmOpts` gains `FILE *out` (the printer). `VM_DEFAULTS` sets it to NULL; `vm_run` with a NULL printer treats every character as written successfully and discards it. The backend sets it to its `out` argument.
- Produces, in `tests/helpers.h`: `ErrCode t_run_out(const char *src, const char *names, uint64_t *vals, char *out, size_t n);` — as `t_run`, with the printer directed to a temporary file whose contents are copied to `out` (NUL-terminated).

`cmd` with operation 1 (`docs/machines.md`, "Proposed: ФЭСМ-2"):

1. Read `a` as any operand is read.
2. A value above 0x10FFFF or in 0xD800–0xDFFF: `R_BAD_CHARACTER`.
3. Write its UTF-8 encoding to the printer.
4. If the value is 10, flush the printer.
5. Write to `dst`: 1 if the stream's error flag is set, else 0. Never clear the flag.

Any other operation code is malformed IR. A `cmd` counts as one step.

- [ ] **Step 1: Write the failing tests** in `tests/test_vm.c`:

```c
TEST(printer) {
    char out[64];
    CHECK(t_run_out(P("(1,72,0,a); x:=1076; (1,x,0,b); (1,10,0,c); стоп"), "a,b,c", v, out, sizeof out) == E_OK);
    CHECK_STR(out, "Hд\n");
    CHECK(v[0] == 0 && v[1] == 0 && v[2] == 0);
    CHECK(t_run_out(P("(1,128512,0,r); стоп"), "", v, out, sizeof out) == E_OK);
    CHECK_STR(out, "\xF0\x9F\x98\x80");
    CHECK(t_run_out(P("(1,0,0,r); стоп"), "", v, out, sizeof out) == E_OK);
    CHECK(t_run_out(P("список A[2×9]; (1,65,0,A[2]); r:=A[2]; стоп"), "r", v, out, sizeof out) == E_OK && v[0] == 0);
}
TEST(printer_failures) {
    char out[8];
    CHECK(t_run_out(P("(1,55296,0,r); стоп"), "", v, out, sizeof out) == R_BAD_CHARACTER);
    CHECK(t_run_out(P("(1,57343,0,r); стоп"), "", v, out, sizeof out) == R_BAD_CHARACTER);
    CHECK(t_run_out(P("(1,1114112,0,r); стоп"), "", v, out, sizeof out) == R_BAD_CHARACTER);
    CHECK(t_run_out(P("(1,x,0,r); стоп"), "", v, out, sizeof out) == R_UNINIT);
    CHECK(t_run_out(P("слово W[3:6]; (1,65,0,W[1]); (1,65,0,W[3]); стоп"), "", v, out, sizeof out) == R_FIELD_INDEX);
    CHECK(t_run(P("(1,65,0,r); стоп"), "r", v) == E_OK && v[0] == 0);          /* no printer attached */
}
TEST(printer_counts_one_step) {
    VmOpts o = VM_DEFAULTS; o.max_steps = 2;
    CHECK(t_run_with(P("(1,65,0,r); (1,65,0,r); (1,65,0,r); стоп"), o, "", v) == R_STEP_LIMIT);
}
```

- [ ] **Step 2: Run** `make test T=vm`. Expected: FAIL.

- [ ] **Step 3: Implement.**

- [ ] **Step 4: Add corpus programs** in `tests/corpus/profile-portable-45/`, each with `source: docs/machines.md`:

| File | Source | `args:` | Expect |
|---|---|---|---|
| `print-line` | `начало (1,72,0,r); (1,105,0,r); (1,10,0,r); стоп конец*` | `run` | exit 0, `stdout: Hi` |
| `print-cyrillic` | `начало (1,1076,0,r); (1,1072,0,r); (1,10,0,r); стоп конец*` | `run` | exit 0, `stdout: да` |
| `print-then-dump` | `начало (1,72,0,r); (1,10,0,r); стоп конец*` | `run --dump r` | exit 0, `stdout: H`, `stdout: r=0` |
| `print-bad-character` | `начало (1,55296,0,r); стоп конец*` | `run` | exit 2, `stderr: R_BAD_CHARACTER` |
| `command-unknown-operation` | `начало (2,65,0,r); стоп конец*` | `check` | exit 1, `stderr: P_MACHINE_COMMAND` |
| `command-unused-field` | `начало (1,65,5,r); стоп конец*` | `check` | exit 1, `stderr: P_MACHINE_COMMAND` |
| `command-label-as-data` | `начало М: (1,65,0,r); y:=М; стоп конец*` | `check` | exit 1, `stderr: P_LABEL_AS_DATA` |
| `old-machine-version` | `машина ФЭСМ-1; начало стоп конец*` | `check` | exit 1, `stderr: E_FEATURE_UNKNOWN` |

- [ ] **Step 5: Add the CLI test** in `tests/test_cli.sh`, skipped when `/dev/full` does not exist. A temporary program:

```
начало
    (1,65,0,a); (1,10,0,b);
    a=1? да Рано;
    b=1? да Отказ;
    стоп;
Рано:  x:=1; y:=x−2;
Отказ: z:=0; y:=1/z
конец*
```

Run `run FILE > /dev/full`. Expect exit 2 and stderr containing `R_DIV_ZERO`: the first character was accepted (`a` = 0) and the line break reported the failure (`b` = 1). stderr must not contain `R_NEGATIVE`.

- [ ] **Step 6: Run** `make && make test && make lint`. Expected: all pass.

- [ ] **Step 7: Commit**

```bash
git add -A
git commit -m "feat: the ФЭСМ-2 printer command in the VM"
```

---

### Task 5: Documents

**Files:**
- Modify: `docs/fesm.md`, `docs/ir.md`, `docs/machines.md`, `README.md`, `AGENTS.md`, `docs/README.md`

- [ ] **Step 1: `docs/fesm.md`.** Version 2 throughout. Add a section "Machine commands": the four-field form, and the printer command with its meaning, result, the line-oriented behaviour and `R_BAD_CHARACTER`, taken from `docs/machines.md`. Add `R_BAD_CHARACTER` to the failure codes. Move in the section "What a backend must provide" from `docs/ir.md`, retitled "What a ФЭСМ backend must provide", and add the printer to it. Update the `--print-config` sample.

- [ ] **Step 2: `docs/ir.md`.** Add `I_CMD` to the instruction table and the listing grammar (`"cmd" SP number SP opd SP opd " -> " (opd | "_")`), stating that the IR gives it no meaning. Add "raw machine command → `cmd`" to "How source lowers" for a defined set. Replace "What a backend must provide" with one paragraph pointing to the machine's document. Add an example listing for `x:=65; (1, x, 0, r)`.

- [ ] **Step 3: `docs/machines.md`.** "Proposed: ФЭСМ-2" becomes "ФЭСМ-2", implemented; the "Machines today" table and "What this changes" reflect the built state; the operation code is no longer provisional.

- [ ] **Step 4: `README.md`, `AGENTS.md`, `docs/README.md`.** README: a short "Printing" example using the command. AGENTS: State (ФЭСМ-2, the printer), "Things that will surprise you" (the printer transmits on a line break; a backend belongs to one machine version), "Adding things" (a command: a row in the machine's set, a case in the VM, a row in `docs/fesm.md`). Index: statuses of `machines.md` and `fesm.md`, and this plan as a record.

- [ ] **Step 5: Verify** every listing pasted into the documents by running `./build/epsilon ir` or `run` on it. Run `make && make test && make lint`.

- [ ] **Step 6: Commit**

```bash
git add -A
git commit -m "docs: ФЭСМ-2, machine commands and the cmd instruction"
```
