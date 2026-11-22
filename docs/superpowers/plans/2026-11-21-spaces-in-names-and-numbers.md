# Spaces Inside Names and Numbers Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** In the program text, name parts written with spaces between them are one name and digit groups are one number, as in ALGOL 60.

**Architecture:** One joining pass over each file's program tokens, after the header is split off and before the needed files are spliced in. It produces ordinary `T_NAME` and `T_NUMBER` tokens whose text has no spaces, so the expander, parser and checker compare names exactly as today. The pass records where joined names stand; the checker uses that for one warning.

**Tech Stack:** C11, libc, POSIX. `make`, `make test`, `make lint`.

**Spec:** `docs/superpowers/specs/2026-11-21-spaces-in-names-and-numbers-design.md`

## Global Constraints

- Read `AGENTS.md` first. A task is done when `make`, `make test` and `make lint` pass with no warnings.
- Write the failing test first. Tests assert on error code, location or values; a message is checked with `strstr` only where a step says so.
- The header is not touched: joining starts at the file's first `начало`.
- A joined token's `text` is the parts written together with no space; its `loc` is the first part's. Every message and `--dump` shows the joined form (`idlist`).
- `epsilon tokens FILE` shows the lexer's tokens, not joined; `tokens --expanded` shows them joined.
- Allowed under `--strict-1972`.
- Do not edit the LS or PE files. Commit messages carry no attribution trailers.

## Review Focus

- A name split across a line break joins (`S` at the end of one line, `лев` on the next).
- An existing test whose source has two adjacent names or numbers now means something else: each such test is found and decided, not silently changed (Task 1, Step 5).
- A needed file's names join in that file; a `ь` name with a space stays private (`ь сч` is `ьсч`).
- On `М220` significance is counted after joining: `id list` and `id lisp` are the same name (`idlis`).
- An open procedure whose name, formal or actual has a space expands as if written together.

Each has a test in the task named below.

---

### Task 1: The joining pass

**Files:**
- Modify: `src/token.h`, `src/lexer.c`, `src/diag.h`, `src/translate.c`, `src/feature.c`, `src/main.c`
- Test: `tests/test_expand.c` (or `tests/test_lexer.c` if the file's helpers fit better), `tests/test_needed.c`, `tests/test_cli.sh`

**Interfaces:**
- Produces, in `src/token.h`:
  ```c
  /* Joins name parts and digit groups written with spaces (docs/fesm.md, "Source text").
     toks: a file's tokens from its first начало, ending with T_EOF or not; n of them.
     Records each joined name's location in d->joins; warns W_JOINED_NUMBER. */
  TokenVec join_spaced(Arena *, Diag *, const Token *toks, size_t n);
  ```
- Produces, in `src/diag.h`: `X(W_JOINED_NAME) X(W_JOINED_NUMBER)` in `ERR_CODES`; in `Diag`, `struct { SrcLoc *data; size_t len, cap; } joins;`; and `bool diag_joined(const Diag *, SrcLoc)` (true if a joined name starts at that file, line and column; `exp` is ignored).
- Rules of the pass:
  - A `T_NAME` or `T_PNAME` absorbs every `T_NAME`, `T_PNAME` and `T_NUMBER` directly after it. The result keeps the first token's kind and `loc`.
  - A `T_NUMBER` directly followed by `T_NUMBER`s is one `T_NUMBER`, texts concatenated (leading zeros kept).
  - A number followed by a name is left as two tokens.
  - `W_JOINED_NUMBER` at the first group when a group after the first is not exactly three digits or the first is longer than three.

- [ ] **Step 1: Failing tests.** With `t_expanded(src)` (token texts joined by one space):

```c
CHECK_STR(t_expanded("начало id list := 50 000; стоп конец*"), "начало idlist := 50000 ; стоп конец *");
CHECK_STR(t_expanded("начало q 9 a := 001 010; стоп конец*"), "начало q9a := 001010 ; стоп конец *");
CHECK_STR(t_expanded("начало S\nлев := 1; стоп конец*"), "начало Sлев := 1 ; стоп конец *");
CHECK_STR(t_expanded("начало открытая процедура new temp(a b); a b := 1 конец; new temp(x y); стоп конец*"),
          "начало xy := 1 ; стоп конец *");
CHECK(t_err("начало x := 2 y; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_SYNTAX);        /* number then name */
CHECK(t_err("начало x := 'a' 'b'; стоп конец*", "ФЭСМ", STAGE_SEMA) != E_OK);         /* quoted codes do not join */
CHECK(t_err("начало id list := 1; id lisp := 2; стоп конец*", "М220", STAGE_SEMA) == E_OK);   /* idlis */
CHECK(t_err_strict("начало S лев := 50 000; стоп конец*", STAGE_SEMA) == E_OK);
```

Adjust the exact expected strings to how `t_expanded` renders `*` and `;` today (copy a neighbouring test). Run-time: `t_run("начало S лев := 50 000; x := Sлев; стоп конец*", "x", v) == E_OK && v[0] == 50000`.

Warnings, with whatever the tests use to observe a warning (`W_CONFUSABLE` tests show how): `50 000`, `10 001 000`, `210 026 222 141 120` give none; `1 2`, `12 34`, `1234 567` give `W_JOINED_NUMBER` at the first group.

In `tests/test_needed.c`: a needed file `tests/lib/c/Проб.eps` with a public procedure `дай счёт` that returns its private scalar `ь сч`; the program calls `дайсчёт` and has its own `ь сч`, which is a different cell.

In `tests/test_cli.sh`: `--dump "id list"` and `--dump idlist` both print `idlist=…`; `tokens FILE` on `id list` shows two `NAME` lines, `tokens --expanded` one.

- [ ] **Step 2:** Run the tests; the new checks fail.

- [ ] **Step 3: Implement** `join_spaced` in `src/lexer.c` and `diag_joined` in `src/diag.c`.

- [ ] **Step 4: Call it.** In `translate()` on the main file's tokens from `header.body` on, before `splice`. In `src/feature.c` where a needed file's `body`/`nbody` are set. In `src/main.c`, spaces are removed from each `--dump` name.

- [ ] **Step 5: Existing tests.** Run `make test`. For every existing test or corpus program that changed result, decide: if it tested "two adjacent names are an error", replace its source with one that still is an error for its original reason, or delete it if joining is now the defined behaviour. List each in the commit message body.

- [ ] **Step 6:** `make && make test && make lint` pass.

- [ ] **Step 7: Commit** `feat: spaces inside names and numbers`.

---

### Task 2: The name warning and the keyword note

**Files:**
- Modify: `src/sema.c`, `src/parser.c`
- Test: `tests/test_sema.c`, `tests/test_parser.c`

**Interfaces:**
- Consumes: `diag_joined` from Task 1.
- Produces: `W_JOINED_NAME` when a scalar is created implicitly at a location for which `diag_joined` is true and the use that creates it is not the left side of an assignment.

- [ ] **Step 1: Failing tests** (observe warnings as the `W_CONFUSABLE` tests do):

| Source (body) | `W_JOINED_NAME`? |
|---|---|
| `x := t 4; стоп` | yes, at `t` |
| `a := 1; b := 2; x := a b; стоп` | yes |
| `t 4 := 5; x := t 4; стоп` | no |
| `S лев := 0; S лев := S лев + 1; стоп` | no |
| `на con 1; con 1: стоп` | no |
| `список id 1[4×9]; id 1[1] := 2; стоп` | no |
| `замкнутая процедура П(a b); начало x := a b конец; П(1); стоп` | no |
| `t4 := 1; x := t 4; стоп` | no |
| `список A[4×9]; A[i 1] := 5; стоп` | yes, at `i`: a subscript is read |
| `x := t4; стоп` | no: not written with spaces |

Parser note: `t_err("начало длина слова := 5; стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX && strstr(t_msg(), "a name cannot contain")`; and `t_err("начало x := ; стоп конец*", …)` has no such text.

- [ ] **Step 2:** Run; the new checks fail.

- [ ] **Step 3: Sema.** `new_scalar` learns whether it is called for an assignment destination; otherwise it warns when `diag_joined(c->d, loc)`.

- [ ] **Step 4: Parser.** Where a syntax error is raised at a keyword token whose preceding token is a `T_NAME`, the message ends with `; a name cannot contain the keyword '<text>'`.

- [ ] **Step 5:** `make && make test && make lint` pass.

- [ ] **Step 6: Commit** `feat: warn when a spaced name appears by being read`.

---

### Task 3: Corpus and documents

**Files:**
- Create: `tests/corpus/kr72/count-brackets.eps` + `.expect`, `tests/corpus/kr72/spaced-number.eps` + `.expect`, `tests/corpus/core-1972/joined-name-warning.eps` + `.expect`
- Modify: `docs/fesm.md`, `docs/program-header.md`, `docs/upstream.md`, `README.md`, `AGENTS.md`

- [ ] **Step 1: Corpus.**
  - `kr72/count-brackets`: `source: KR72 p. 31`. The book's procedure, as printed:
    ```
    замкнутая процедура Просмотр (Лев, Прав);
    начало
        i := 0; S лев := 0; S прав := 0;
    M1: i := i+1;
        Текст[i] ≠ Лев? да M2; S лев := S лев+1; на M3;
    M2: Текст[i] ≠ Прав? да M3; S прав := S прав+1;
    M3: i < N? да M1
    конец
    ```
    Around it, ours: `N := 6; список Текст [N×9];` filled with the codes `(`=`10010`, `(`, `)`=`10011`, and three other values; a call `Просмотр('22', '23')` with whatever form the existing corpus uses for octal constants as actuals (else two scalars holding the codes); `--dump Sлев,Sправ`, expecting 2 and 1.
  - `kr72/spaced-number`: `source: KR72 p. 22`. `список АЛГОЛ [50 000×9]; код 'comment' = 10 000 001;` then store into `АЛГОЛ[50 000]`, test it with `∈ 'comment'`, dump the result.
  - `core-1972/joined-name-warning`: `x := a b` with `a` and `b` assigned; `stderr: W_JOINED_NAME`, and the exit code the run then gives.

- [ ] **Step 2: `docs/fesm.md`.** In the part on source text: the joining rule, the header's exemption, identity and display (joined form), both warnings with the table from the spec, the keyword limit with examples (`код символа`, `длина слова`), and that `x` is not `×`.

- [ ] **Step 3:** `docs/program-header.md`: names in the header cannot contain spaces. `docs/upstream.md`: a row, LS §3.2 leaves spacing inside names to the implementation; here it is insignificant, after ALGOL 60 and the authors' own `vel tag` / `v el tag`. `README.md`: one paragraph. `AGENTS.md`: State, the pipeline line (the pass), a "Things that will surprise you" entry (two adjacent names are one name; a missing operator is not a syntax error), the corpus count.

- [ ] **Step 4:** `make && make test && make lint` pass.

- [ ] **Step 5: Commit** `docs: spaces inside names and numbers; corpus from KR72`.
