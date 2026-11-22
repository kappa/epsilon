# English Keywords and Header Words Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Every keyword and header word has an English spelling beside the Russian one, accepted anywhere with no mode; a file that mixes the two gets a warning.

**Architecture:** Rows in the lexer's keyword table and the header's word table. `vector of words` is folded into the existing two tokens by the joining pass. One function finds the first word of a file in the other language than the file's first.

**Tech Stack:** C11, libc, POSIX. `make`, `make test`, `make lint`.

**Spec:** `docs/superpowers/specs/2026-11-21-english-keywords-design.md`

**Depends on:** `2026-11-21-spaces-in-names-and-numbers.md` (the joining pass `join_spaced`).

## Global Constraints

- Read `AGENTS.md` first. A task is done when `make`, `make test` and `make lint` pass with no warnings.
- Write the failing test first. Tests assert on error code, location or values.
- Keywords, exactly: `begin` `end` `stop` `goto` `yes` `word` `vector` `const` `code` `procedure` `closed` `open`. No plurals, no `proc`.
- `of` and `words` are not keywords. Only the sequence `vector` `of` `words` is the phrase.
- Header words, exactly: `language` `machine` `description` `descriptions` `library` `needs`. They stay unreserved in the program text.
- Names of machines, features and libraries are not translated.
- Messages keep the Russian spelling (`expected 'начало'`).
- Do not edit the LS or PE files. Commit messages carry no attribution trailers.

## Review Focus

- An existing test or program that uses an English keyword as a name (`end`, `code`, `open`, `word`, `yes`, `stop`…) now fails: each is found and renamed, and listed in the commit message.
- The free text after a closed-procedure header that contains the word `begin` in prose ends there; the same hazard exists for `начало` today. A test pins it.
- A needed file in English used by a Russian program: no warning in either file.
- `vector of words` followed by a spaced name (`vector of words id list [γ×15:15:15]`) declares `idlist`.
- `--strict-1972` on a program that opens with `begin`.

---

### Task 1: Keywords

**Files:**
- Modify: `src/lexer.c`
- Test: `tests/test_lexer.c`, `tests/test_parser.c`, `tests/test_vm.c`

**Interfaces:**
- Produces: the English words lex to the same `TokKind` as their Russian counterparts (`begin`→`T_BEGIN`, `end`→`T_END`, `stop`→`T_STOP`, `goto`→`T_GOTO`, `yes`→`T_YES`, `word`→`T_WORD`, `vector`→`T_VECTOR`, `const`→`T_CONST`, `code`→`T_CODE`, `procedure`→`T_PROC`, `closed`→`T_CLOSED`, `open`→`T_OPEN`). `join_spaced` turns `T_VECTOR`, name `of`, name `words` into `T_VECTOR`, `T_WORDS_OF`.

- [ ] **Step 1: Failing tests.**

```c
CHECK_STR(t_kinds("begin x := 1; stop end*", false), "BEGIN NAME ASSIGN NUMBER SEMI STOP END STAR");
uint64_t v[3];
CHECK(t_run("begin vector a[10*9]; i := 0; k: i := i+1; a[i] := i; i < 10 ? yes k; s := a[7]; stop end*", "s", v) == E_OK && v[0] == 7);
CHECK(t_run("begin word w[18:3:11]; const c = 101; code 'p' = 1010; w[2] := 5; x := w[2]; stop end*", "x", v) == E_OK && v[0] == 5);
CHECK(t_run("begin closed procedure P(a); begin r := a + 1 end; open procedure Q(b); begin b := 2 end; P(4); Q(y); goto m; m: stop end*", "r,y", v) == E_OK && v[0] == 5 && v[1] == 2);
CHECK(t_run("begin vector of words L[4*3:6]; L[2,1] := 3; x := L[2,1]; stop end*", "x", v) == E_OK && v[0] == 3);
CHECK(t_run("begin vector of words id list[4*3:6]; id list[1,2] := 9; x := idlist[1,2]; stop end*", "x", v) == E_OK && v[0] == 9);
CHECK(t_run("begin of := 1; words := 2; x := of + words; stop end*", "x", v) == E_OK && v[0] == 3);   /* not reserved */
CHECK(t_run("begin vector of[4*9]; of[1] := 1; x := of[1]; stop end*", "x", v) == E_OK);              /* 'of' alone is a name */
CHECK(t_err("начало end := 1; стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX);                       /* reserved everywhere */
CHECK(t_err("begin proc := 1; stop end*", "ФЭСМ", STAGE_SEMA) == E_OK);                              /* proc is a name */
CHECK(t_err_strict("begin x := 1; stop end*", STAGE_LEX) == E_ALIAS_IN_STRICT);
CHECK(t_err_strict("начало x := 1; stop конец*", STAGE_LEX) == E_ALIAS_IN_STRICT);
/* LS §3.6: the free text ends at begin */
CHECK(t_run("begin closed procedure P(a); adds one to a begin r := a + 1 end; P(1); stop end*", "r", v) == E_OK && v[0] == 2);
CHECK(t_run("начало замкнутая процедура П(a); a note begin r := a + 1 конец; П(1); стоп конец*", "r", v) == E_OK && v[0] == 2);
```

Fix the expected kind string and the helper names to the files' existing ones.

- [ ] **Step 2:** Run; the new checks fail.

- [ ] **Step 3: Implement.** Keyword rows; under `strict` an English keyword anywhere is `E_ALIAS_IN_STRICT`, including a first `begin`; `skip_annotation` stops in front of `начало` or `begin`; the `of words` fold in `join_spaced`.

- [ ] **Step 4: Existing tests.** Run `make test`; rename any name that is now a keyword and list it in the commit message.

- [ ] **Step 5:** `make && make test && make lint` pass.

- [ ] **Step 6: Commit** `feat: English keywords`.

---

### Task 2: Header words and the mixed-spelling warning

**Files:**
- Modify: `src/header.c`, `src/diag.h`
- Test: `tests/test_header.c`, `tests/test_needed.c`

**Interfaces:**
- Produces: `language`→`HE_LANGUAGE`, `machine`→`HE_MACHINE`, `description`/`descriptions`→`HE_DESCRIPTION`, `library`→`HE_LIBRARY`, `needs`→`HE_NEED`. `X(W_MIXED_KEYWORDS)` in `ERR_CODES`.
- The warning: for each file, take in source order the header words of its entries and its keyword tokens (`T_BEGIN` … `T_OPEN`). A word is English if its first byte is ASCII. The first word fixes the file's language; the first word of the other language draws `W_MIXED_KEYWORDS` at its location, once per file, naming both words.

- [ ] **Step 1: Failing tests.**

```c
CHECK(t_err("language Эпсилон-1972; machine ФЭСМ; description \"a\"; needs строки; begin x := \"я\"; stop end*", NULL, STAGE_SEMA) == E_OK);
CHECK(t_err("descriptions \"a\", \"b\"; begin stop end*", NULL, STAGE_SEMA) == E_OK);
CHECK(t_err("begin language := 1; needs := 2; stop end*", NULL, STAGE_SEMA) == E_OK);        /* unreserved in the text */
CHECK(t_err("machine М220; begin stop end*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_CONFLICT);
```

Warnings (observe as the `W_CONFUSABLE` tests do), with the location of the warning:

| Source | Warning at |
|---|---|
| `начало x := 1; stop конец*` | `stop` |
| `begin x := 1; стоп end*` | `стоп` |
| `машина ФЭСМ; begin stop end*` | `begin` |
| `machine ФЭСМ; начало стоп конец*` | `начало` |
| `начало x := 1; stop; goto m; m: стоп конец*` | `stop` only, once |
| `begin x := 1; stop end*` | none |
| `начало x := y - 1 <= 2 ? да m; m: стоп конец*` | none: operators do not count |

In `tests/test_needed.c`: a needed file `tests/lib/c/Англ.eps` written with `library Англ-1; begin … end*` and needed by a Russian program gives no warning; the same file with one Russian keyword inside warns at that word, in that file.

- [ ] **Step 2:** Run; the new checks fail.

- [ ] **Step 3: Implement** in `src/header.c`: the rows, and the check at the end of `header_parse`, which sees the whole file's tokens.

- [ ] **Step 4:** `make && make test && make lint` pass.

- [ ] **Step 5: Commit** `feat: English header words; warn on mixed spellings`.

---

### Task 3: Corpus and documents

**Files:**
- Create: `tests/corpus/english/sum55.eps` + `.expect`, `tests/corpus/english/ascii-only.eps` + `.expect`, `tests/corpus/english/mixed.eps` + `.expect`, `tests/corpus/english/strict.eps` + `.expect`, `tests/corpus/pr74/declarations.eps` + `.expect`
- Modify: `docs/fesm.md`, `docs/program-header.md`, `docs/upstream.md`, `docs/README.md` if it lists groups, `README.md`, `AGENTS.md`

- [ ] **Step 1: Corpus.**
  - `english/sum55`: `tests/corpus/core-1972/sum55.eps` with English keywords; same expectation; `source: LS Appendix E`.
  - `english/ascii-only`: the program of the spec's "Result" section with the header `language Эпсилон-1972;` removed, so the file is pure ASCII; a `--dump`.
  - `english/mixed`: `stderr: W_MIXED_KEYWORDS`, `exit: 0`.
  - `english/strict`: `args: check --strict-1972`, `stderr: E_ALIAS_IN_STRICT`.
  - `pr74/declarations`: `source: PR74 pp. 429–430`. The interpreter's opening declarations as printed, with sizes given: `vector record [β × 15]; vector of words id list [γ × 15:15:15]; vector stack [λ × 15]; vector con list [η × 45]; vector temp list [ν × 45]; vector f of val [π × 45];` and `const vel tag = '3'`; then `t1 := v el tag; f of val[1] := t1; x := f of val[1];`. The sizes `β`…`π` are scalars assigned before the declarations (ours). `×` replaces the transcription's `x`. Expect `x=3`.

- [ ] **Step 2: Documents.** `docs/fesm.md`: the spellings table beside the ASCII aliases, reserved words, `of words`, the warning, strict. `docs/program-header.md`: the header-word table gains the English column; one English example. `docs/upstream.md`: a row (LS Appendix E is informative and requires no translator to accept both forms; this one accepts both; `proc` is not accepted). `README.md`: an English example beside the Russian one. `AGENTS.md`: "Source text" convention, State, the corpus count and groups.

- [ ] **Step 3:** `make && make test && make lint` pass.

- [ ] **Step 4: Commit** `docs: English keywords; corpus in English and from PR74`.
