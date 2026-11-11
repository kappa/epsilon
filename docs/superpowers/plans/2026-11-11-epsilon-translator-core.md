# Epsilon Translator (Core + portable-45) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A command-line translator, `epsilon`, that checks 1972 reference-language EPSILON source and executes it under the deterministic `portable-45` profile.

**Architecture:** A pipeline of small C modules: UTF-8 lexer → token-level open-procedure expansion → parser (AST) → semantic checks → lowering to a flat, self-contained IR → backend. The only backend in this plan is a VM; the IR holds no pointers into the AST or symbol tables, so later backends (JavaScript, LLVM) consume `IrProgram` alone through a one-function `Backend` interface. Historical profiles (`m220`, `besm6`, `minsk22`) are check-only: their static restrictions are enforced, nothing is executed.

**Tech Stack:** C11, standard libc only (no POSIX calls in `src/`). `make` + `cc`. Tests: a header-only assert harness in C and a POSIX `sh` corpus runner (tooling, not part of the translator).

**Spec:** `EPSILON-Language-Specification-v0.1.md` (cited as **LS**) and `EPSILON-Profiles-and-Extensions-v0.1.md` (cited as **PE**), both in the repository root.

**Scope:** PE §8 build steps 1–2. Not in this plan: `aoc-io`, `signed-integers`, hash-map library, allocator service, floating point, manifest files, library catalogs, Катунь, the debugger. Each gets its own plan.

## Global Constraints

- `src/` compiles with `cc -std=c11 -Wall -Wextra -Wpedantic -Werror` and includes only ISO C headers.
- Test builds add `-g -fsanitize=address,undefined`; a sanitizer report is a test failure.
- Never commit before the task's tests pass. One commit per task.
- Source files are UTF-8. Names are case-sensitive and never normalised; Latin `A` and Cyrillic `А` are different names (LS §3.5 leaves this unresolved; this is our documented choice).
- No extension syntax is accepted: no comments, no nested expressions, no negative literals, no strings (LS §3.6, App. A item 5; PE §3 isolation guarantee).
- UNDEFINED / UNRESOLVED cases of the spec are never silently given a value. Under `portable-45` each becomes a named deterministic runtime failure (table below). Never truncate, wrap, or zero-fill.
- Every diagnostic carries a stable code (`E_…` core error, `P_…` profile error, `R_…` runtime failure, `W_…` warning). Tests assert on codes, never on message wording.
- Diagnostic line format: `FILE:LINE:COL: error[E_DUP_NAME]: message` (class word is `error`, `profile error`, `runtime failure` or `warning`); one extra line `FILE:LINE:COL: note: in expansion of open procedure 'NAME'` per expansion level, innermost first. LINE and COL are 1-based, COL counts code points.
- Exit codes: 0 `стоп` reached (or check passed); 1 translation error (core or profile); 2 runtime failure; 64 usage error.
- The first error aborts translation (`diag_fail` does `longjmp`). All translation memory comes from one arena freed at exit.

### portable-45@0.1 decisions (fills PE §2 "TBD" rows — choices of this profile, not historical claims)

| Area | Decision | Failure code |
|---|---|---|
| Word | 45 bits in a `uint64_t`; upper 19 bits always zero | |
| `+ − × /` | Both operands and the result must be ≤ 2³⁶−1 = 68719476735 | `R_ARITH_RANGE` |
| `−` below zero | Failure | `R_NEGATIVE` |
| `/` by zero | Failure; otherwise integer part of the quotient | `R_DIV_ZERO` |
| `& ∨ ⊕`, comparisons | Full 45-bit unsigned | |
| `← →` | Literal count 0…45 (larger is a translation error `E_SHIFT_COUNT`); bits leaving the word are dropped, zeros enter | |
| Value too wide for a field / list element | Failure | `R_FIELD_OVERFLOW` |
| Memory | Word-addressed. Address 0 is never valid. Cells 1…S are static: one per scalar, word and list header, in textual order of first appearance (destination before right-hand side), then call temporaries. Heap starts at S+1, bump-allocated, never freed. Default limit 1 048 576 words (`--memory`) | `R_OUT_OF_MEMORY` |
| List declaration | Allocates ⌈len / ⌊45/width⌋⌉ fresh cells each execution. Zero cells needed ⇒ header := 0 | |
| Element / field access | Element number 0 fails; the computed cell must lie in 1…heap top. No per-list bounds check (headers are freely reassignable, LS §2.6) | `R_INDEX_ZERO`, `R_BAD_ADDRESS`, `R_FIELD_INDEX` |
| Uninitialised storage | Per-cell "defined" flag. Reading an undefined cell (whole or part) fails. Writing a field/element into an undefined cell defines it with the other bits zero | `R_UNINIT` |
| `∈` on pattern of n bits | True iff value < 2ⁿ and `lo ≤ (value & mask) ≤ hi` | |
| Evaluation order | Right-hand side operands left to right, then destination subscripts | |
| Closed call | All actuals evaluated first, then assigned to formals left to right. Return stack depth 1024. Recursion runs mechanically on the shared global formals; no reentrancy is promised | `R_CALL_DEPTH`, `R_RETURN_WITHOUT_CALL` |
| Reaching `конец*` | Failure | `R_FELL_OFF_END` |
| Step limit | `--max-steps N`, default unlimited | `R_STEP_LIMIT` |
| Raw machine commands, labels as data | Rejected at translation | `P_MACHINE_COMMAND`, `P_LABEL_AS_DATA` |
| Significant name length | Whole name | |
| `список слов` | Supported (LS §4.5 documents it for Minsk-22; enabling it here is a profile choice) | |
| Limits | Source ≤ 16 MiB; open-procedure nesting ≤ 256; expanded program ≤ 4 000 000 tokens | `E_SOURCE_TOO_BIG`, `E_OPEN_DEPTH`, `E_OPEN_SIZE` |

### Source adapter (LS §3.2–3.3: implementation-defined, documented here)

- Whitespace (space, tab, CR, LF) separates tokens and never occurs inside a name or number. A leading UTF-8 BOM is skipped.
- Letters: Latin `A–Z a–z`, Cyrillic U+0410–U+044F plus `Ё ё`, Greek U+0391–U+03A9 and U+03B1–U+03C9.
- Reserved words (exact lowercase spelling): `начало конец стоп на да слово список константа код процедура замкнутая открытая слов`, plus plural describers `слова списки константы коды`, which lex to the same token kind as their singular.
- ASCII aliases, rejected with `E_ALIAS_IN_STRICT` under `--strict-1972`:

| Canonical | `−` | `×` | `∨` | `⊕` | `←` | `→` | `↑` | `≤` | `≥` | `≠` | `∈` | `∉` |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Alias | `-` | `*` | `\|` | `^` | `<<` | `>>` | `@` | `<=` | `>=` | `!=` | `~` | `!~` |

  `*` always lexes as `T_STAR`; the parser accepts it as `×` in expressions and list declarations unless strict.

## Review Focus

1. **Latin/Cyrillic look-alike names** (`A` vs `А`, `M1` vs `М1`): they stay distinct, and the translator warns `W_CONFUSABLE` when a new implicit scalar looks identical to an existing name. Test in Task 5.
2. **Decimal-looking constant bodies** (`константа N=128`): the body is binary (LS §3.4), so this is `E_BAD_BITS` and the message says the digits are binary and octal needs quotes. Test in Task 4.
3. **Self-recursive open procedure**: stops with `E_OPEN_DEPTH`, never hangs or exhausts memory. Test in Task 3.
4. **Damaged input bytes** (BOM, CRLF, invalid UTF-8, NUL, quote or annotation unterminated at end of file): BOM/CRLF accepted; the rest are located errors, never a crash. Tests in Task 2.
5. **Program that never stops** (`М: на М`): `--max-steps` ends it with `R_STEP_LIMIT` and exit code 2. Test in Task 7.

## File Structure

```
Makefile                 build/epsilon; `make test` (sanitized unit tests + corpus); `make test T=lexer`
src/util.[ch]            Arena, VEC_PUSH growable arrays, UTF-8 decode
src/diag.[ch]            SrcLoc, expansion chain, ErrCode, Diag (jmp_buf), printing
src/profile.[ch]         Profile table, significant-prefix name keys
src/token.h, lexer.c     Token kinds, lexer, annotation skipping
src/expand.[ch]          Open-procedure expansion on token vectors
src/ast.h, parser.c      AST and recursive-descent parser
src/sema.[ch]            Global symbol table and all static checks
src/ir.[ch]              IR types and text printer
src/lower.c              AST + symbols → IrProgram (static address layout)
src/vm.[ch]              portable-45 virtual machine
src/backend.[ch]         Backend interface and registry (one entry: vm)
src/translate.[ch]       Runs pipeline stages under setjmp
src/main.c               CLI
tests/test.h             TEST / RUN / CHECK / CHECK_U64 / CHECK_STR
tests/helpers.[ch]       t_err, t_kinds, t_expanded, t_parse, t_run
tests/test_<module>.c    One executable per module, links all of src/ except main.c
tests/run_corpus.sh      Runs tests/corpus/<group>/*.eps against sidecar .expect files
tests/corpus/            core-1972/ profile-portable-45/ profile-m220/ negative-feature-tests/
docs/portable-45.md      Published profile contract (LS §9.4 disclosure)
```

All test programs below use `#define P(body) "начало " body " конец*"`.

---

### Task 1: Foundation — build, arena, UTF-8, diagnostics, profiles

**Files:**
- Create: `Makefile`, `.gitignore` (`build/`), `src/util.h`, `src/util.c`, `src/diag.h`, `src/diag.c`, `src/profile.h`, `src/profile.c`, `tests/test.h`, `tests/test_base.c`

**Interfaces:**
- Produces:

```c
/* util.h */
typedef struct Arena Arena;
Arena *arena_new(void);
void  *arena_alloc(Arena *, size_t);              /* zeroed; aborts the process on host OOM */
char  *arena_strndup(Arena *, const char *, size_t);
void   arena_free(Arena *);
int    utf8_decode(const char *s, const char *end, uint32_t *cp); /* bytes used; 0 = invalid/overlong/surrogate */
#define VEC_PUSH(arena, vec, item)                /* vec is any struct { T *data; size_t len, cap; } */

/* diag.h */
typedef struct { uint32_t line, col, exp; } SrcLoc;          /* exp: 0 = written by the user, else index into Diag.exps */
typedef struct { SrcLoc call; const char *macro; } Expansion; /* call.exp links to the enclosing expansion */
typedef enum { E_OK = 0,
  E_SOURCE_TOO_BIG, E_BAD_UTF8, E_BAD_CHAR, E_UNTERMINATED_QUOTE, E_ALIAS_IN_STRICT,
  E_OPEN_SYNTAX, E_OPEN_ARITY, E_OPEN_DEPTH, E_OPEN_SIZE, E_OPEN_FORMAL_IN_INNER,
  E_SYNTAX, E_TRAILING, E_NUM_RANGE, E_BAD_BITS, E_CODE_RANGE, E_WIDTH,
  E_DUP_NAME, E_UNDEF_LABEL, E_UNDECLARED, E_USE_BEFORE_DECL, E_KIND, E_BAD_NAME,
  E_RESERVED_NAME, E_ARITY, E_FIELD_INDEX, E_SHIFT_COUNT,
  P_INDEX_FORM, P_FORMAL, P_WORD_LIST, P_MACHINE_COMMAND, P_LABEL_AS_DATA, P_NO_BACKEND,
  R_ARITH_RANGE, R_NEGATIVE, R_DIV_ZERO, R_FIELD_OVERFLOW, R_UNINIT, R_BAD_ADDRESS,
  R_INDEX_ZERO, R_FIELD_INDEX, R_OUT_OF_MEMORY, R_CALL_DEPTH, R_RETURN_WITHOUT_CALL,
  R_FELL_OFF_END, R_STEP_LIMIT,
  W_CONFUSABLE } ErrCode;
typedef struct {
    const char *file; jmp_buf jb; FILE *warn_out;            /* warn_out NULL = count only */
    ErrCode code; SrcLoc loc; char msg[512];
    struct { Expansion *data; size_t len, cap; } exps;       /* index 0 is unused */
    int warnings;
} Diag;
const char *err_name(ErrCode);                               /* "E_DUP_NAME" */
_Noreturn void diag_fail(Diag *, ErrCode, SrcLoc, const char *fmt, ...);  /* records, then longjmp(jb, 1) */
void diag_set (Diag *, ErrCode, SrcLoc, const char *fmt, ...);            /* records without jumping (VM) */
void diag_warn(Diag *, ErrCode, SrcLoc, const char *fmt, ...);
void diag_print(const Diag *, FILE *);                       /* the recorded failure, in the Global Constraints format */

/* profile.h */
typedef struct {
    const char *name, *id;                 /* "portable-45", "portable-45@0.1" */
    unsigned word_bits, arith_bits, sig_chars;   /* sig_chars 0 = whole name */
    bool index_sum, formal_any_kind, word_lists, machine_commands, executable;
} Profile;
const Profile *profile_find(const char *name);   /* NULL if unknown */
const char *name_key(Arena *, const Profile *, const char *utf8, size_t len); /* first sig_chars code points, NUL-terminated */
```

Profile table (LS §2.1):

| name | id | word | arith | sig | index_sum | formal_any_kind | word_lists | machine_commands | executable |
|---|---|---|---|---|---|---|---|---|---|
| portable-45 | portable-45@0.1 | 45 | 36 | 0 | yes | yes | yes | no | yes |
| m220 | m220@0.1 | 45 | 36 | 5 | no | no | no | yes | no |
| besm6 | besm6@0.1 | 48 | 40 | 6 | yes | yes | no | yes | no |
| minsk22 | minsk22@0.1 | 36 | 36 | 6 | yes | yes | yes | yes | no |

- [ ] **Step 1: Write the failing tests** in `tests/test_base.c`

```c
TEST(utf8) {
    uint32_t cp; const char *s = "н−";
    CHECK(utf8_decode(s, s + 5, &cp) == 2 && cp == 0x43D);
    CHECK(utf8_decode(s + 2, s + 5, &cp) == 3 && cp == 0x2212);
    CHECK(utf8_decode("\xff", "\xff" + 1, &cp) == 0);
    CHECK(utf8_decode("\xd0", "\xd0" + 1, &cp) == 0);          /* truncated sequence */
}
TEST(profiles) {
    const Profile *m = profile_find("m220"), *p = profile_find("portable-45");
    CHECK(m->word_bits == 45 && m->arith_bits == 36 && m->sig_chars == 5 && !m->index_sum && !m->executable);
    CHECK(p->sig_chars == 0 && p->executable && !p->machine_commands);
    CHECK(profile_find("besm6")->word_bits == 48 && profile_find("minsk22")->word_bits == 36);
    CHECK(profile_find("pdp11") == NULL);
}
TEST(name_keys) {
    Arena *a = arena_new();
    CHECK_STR(name_key(a, profile_find("m220"), "Выборка", strlen("Выборка")), "Выбор");
    CHECK_STR(name_key(a, profile_find("portable-45"), "Выборка", strlen("Выборка")), "Выборка");
    arena_free(a);
}
TEST(diag_format) {
    Diag d = {0}; d.file = "t.eps"; char buf[256] = {0};
    Expansion e = { { 9, 2, 0 }, "выборка" };
    VEC_PUSH(NULL, d.exps, e); VEC_PUSH(NULL, d.exps, e);       /* index 1 is the real entry */
    if (!setjmp(d.jb)) diag_fail(&d, E_DUP_NAME, (SrcLoc){3, 5, 1}, "name '%s'", "A");
    FILE *f = tmpfile(); diag_print(&d, f); rewind(f); fread(buf, 1, 255, f); fclose(f);
    CHECK_STR(buf, "t.eps:3:5: error[E_DUP_NAME]: name 'A'\n"
                   "t.eps:9:2: note: in expansion of open procedure 'выборка'\n");
    CHECK_STR(err_name(R_UNINIT), "R_UNINIT");
}
```

`VEC_PUSH` with a NULL arena uses `realloc`.

- [ ] **Step 2: Run `make test T=base`** — expected: build fails, headers missing.
- [ ] **Step 3: Implement** the Makefile (`all`, `test`, `clean`; `T=` selects one `tests/test_$(T).c`), `tests/test.h`, and the three modules to the signatures above.
- [ ] **Step 4: Run `make test T=base`** — expected: `4 tests, 0 failures`.
- [ ] **Step 5: Commit** — `git init` first (the directory is not yet a repository); `git add -A && git commit -m "build: foundation (arena, utf8, diagnostics, profiles)"`.

---

### Task 2: Lexer

**Files:**
- Create: `src/token.h`, `src/lexer.c`, `src/translate.h`, `src/translate.c`, `tests/helpers.h`, `tests/helpers.c`, `tests/test_lexer.c`

**Interfaces:**
- Consumes: Task 1.
- Produces:

```c
/* token.h */
typedef enum { T_EOF, T_NAME, T_PNAME, T_NUMBER, T_QUOTED,
  T_BEGIN, T_END, T_STOP, T_GOTO, T_YES, T_WORD, T_LIST, T_WORDS_OF, T_CONST, T_CODE, T_PROC, T_CLOSED, T_OPEN,
  T_COMMA, T_COLON, T_SEMI, T_ASSIGN, T_EQ, T_QUESTION, T_LPAREN, T_RPAREN, T_LBRACK, T_RBRACK, T_STAR,
  T_PLUS, T_MINUS, T_TIMES, T_SLASH, T_AND, T_OR, T_XOR, T_SHL, T_SHR, T_UP,
  T_LT, T_LE, T_GT, T_GE, T_NE, T_IN, T_NOTIN } TokKind;
typedef struct { TokKind kind; const char *text; uint32_t len; SrcLoc loc; } Token;   /* text: NUL-terminated arena copy */
typedef struct { Token *data; size_t len, cap; } TokenVec;                            /* always ends with T_EOF */
const char *tok_name(TokKind);                 /* enum spelling without "T_": "BEGIN", "NAME" */
TokenVec lex(Arena *, Diag *, const char *src, size_t n, bool strict);

/* translate.h — later tasks add stages and fields */
typedef enum { STAGE_LEX } Stage;
typedef struct { TokenVec tokens; } Translation;
bool translate(Arena *, Diag *, const Profile *, const char *src, size_t n,
               bool strict, Stage upto, Translation *out);   /* owns the setjmp; false ⇒ d->code is set */

/* tests/helpers.h — every helper translates under the named profile, non-strict unless stated */
ErrCode     t_err(const char *src, const char *profile, Stage upto);
const char *t_kinds(const char *src, bool strict);   /* "BEGIN NAME ASSIGN …" without EOF, or err_name on failure */
SrcLoc      t_loc(void);                             /* location of the last failure */
const char *t_msg(void);                             /* message of the last failure */
```

Lexing rules beyond the Source adapter section:
- A maximal run of letters and digits is `T_NUMBER` if all digits (`text` keeps leading zeros), a keyword if it matches one, `T_NAME` if it starts with a letter, otherwise `T_PNAME`.
- `'…'` is `T_QUOTED`; `text` is the content between the quotes, bytes preserved. Newline or end of file before the closing quote is `E_UNTERMINATED_QUOTE`.
- `T_WORD`=`слово`/`слова`, `T_WORDS_OF`=`слов`, `T_GOTO`=`на`, `T_YES`=`да`.
- Annotation (LS §3.6): after `T_CLOSED`, the first `T_SEMI` outside parentheses switches to raw skipping until the letter/digit run `начало`, which is then lexed normally. End of file while skipping is `E_SYNTAX`.
- Anything else, including a NUL byte, is `E_BAD_CHAR`; undecodable bytes are `E_BAD_UTF8`.

- [ ] **Step 1: Write the failing tests** in `tests/test_lexer.c`

```c
TEST(basic)    { CHECK_STR(t_kinds(P("A:=1; стоп"), false), "BEGIN NAME ASSIGN NUMBER SEMI STOP END STAR"); }
TEST(names)    { CHECK_STR(t_kinds("2М Σ1 012 'плюсы и минусы' списки слов", false), "PNAME NAME NUMBER QUOTED LIST WORDS_OF"); }
TEST(unicode_ops) {
    CHECK_STR(t_kinds("+ − × / & ∨ ⊕ ← → ↑ < ≤ > ≥ = ≠ ∈ ∉ ? :", true),
              "PLUS MINUS TIMES SLASH AND OR XOR SHL SHR UP LT LE GT GE EQ NE IN NOTIN QUESTION COLON");
}
TEST(aliases) {
    CHECK_STR(t_kinds("- | ^ << >> @ <= >= != ~ !~ *", false), "MINUS OR XOR SHL SHR UP LE GE NE IN NOTIN STAR");
    CHECK_STR(t_kinds("a-b", true), "E_ALIAS_IN_STRICT");
}
TEST(annotation) {
    CHECK_STR(t_kinds("замкнутая процедура НОД(a,b); делитель: 100% #! 'x; начало конец", false),
              "CLOSED PROC NAME LPAREN NAME COMMA NAME RPAREN SEMI BEGIN END");
    CHECK_STR(t_kinds("замкнутая процедура Р; текст без конца", false), "E_SYNTAX");
}
TEST(no_comments) { CHECK_STR(t_kinds("// x", false), "SLASH SLASH NAME"); CHECK_STR(t_kinds("# x", false), "E_BAD_CHAR"); }
TEST(damaged_input) {
    CHECK_STR(t_kinds("\xEF\xBB\xBFстоп\r\n", false), "STOP");
    CHECK_STR(t_kinds("x:=\xff", false), "E_BAD_UTF8");
    CHECK_STR(t_kinds("'abc", false), "E_UNTERMINATED_QUOTE");
    CHECK(t_err("стоп\n  $", "portable-45", STAGE_LEX) == E_BAD_CHAR);
    CHECK(t_loc().line == 2 && t_loc().col == 3);
}
TEST(nul_byte) {    /* cannot go through the C-string helpers */
    Arena *a = arena_new(); Diag d = {0}; Translation t;
    CHECK(!translate(a, &d, profile_find("portable-45"), "x\0y", 3, false, STAGE_LEX, &t) && d.code == E_BAD_CHAR);
    arena_free(a);
}
```

- [ ] **Step 2: Run `make test T=lexer`** — expected: build fails, `token.h` missing.
- [ ] **Step 3: Implement** `lex`, `tok_name`, `translate` (stage LEX; rejects `n` > 16 MiB with `E_SOURCE_TOO_BIG`), and the helpers.
- [ ] **Step 4: Run `make test T=lexer`** — expected: `8 tests, 0 failures`.
- [ ] **Step 5: Commit** — `git commit -m "feat: lexer with documented source adapter"`.

---

### Task 3: Open-procedure expansion

**Files:**
- Create: `src/expand.h`, `src/expand.c`, `tests/test_expand.c`
- Modify: `src/translate.h`, `src/translate.c` (add `STAGE_EXPAND`, field `Expanded expanded`), `tests/helpers.[ch]`

**Interfaces:**
- Consumes: `TokenVec`, `Diag.exps`, `name_key`.
- Produces:

```c
typedef struct { const char *key; SrcLoc loc; } MacroName;
typedef struct { TokenVec tokens; MacroName *macros; size_t nmacros; } Expanded;
Expanded expand_open(Arena *, Diag *, const Profile *, TokenVec in);
/* helpers.h */
const char *t_expanded(const char *src);   /* token texts joined by one space (QUOTED shown with quotes), or err_name */
```

Algorithm (LS §7.9, App. A item 2). One left-to-right pass producing a new token vector; a spliced body is rescanned by recursion with depth+1.

1. **Description** — `T_OPEN T_PROC name [ "(" formal {"," formal} ")" ] T_SEMI T_BEGIN … T_END`, where the closing `T_END` is found by counting nested `T_BEGIN`/`T_END`. Record the macro (name key, formal keys, body tokens between the outer `T_BEGIN` and `T_END`) and emit nothing; the surrounding `;` stay and form empty operators. Malformed header or missing `T_END` → `E_OPEN_SYNTAX`. Name already recorded → `E_DUP_NAME`. If the body contains a nested `T_OPEN` description in which any token is a formal of the outer one → `E_OPEN_FORMAL_IN_INNER`.
2. **Call** — a `T_NAME`/`T_PNAME` whose key is a recorded macro and whose previous emitted token is `T_BEGIN`, `T_SEMI` or `T_COLON`. If followed by `T_LPAREN`, actuals are split at commas of depth 0, depth counting both `()` and `[]`; semicolons belong to the actual; `()` gives zero actuals. End of input before the closing `)` → `E_OPEN_SYNTAX`. Count ≠ formals → `E_OPEN_ARITY`.
3. **Substitution** — copy the body; each `T_NAME`/`T_PNAME` token whose key equals a formal is replaced by that actual's tokens. Every copied body token gets `loc.exp` = a new `Expansion{call site loc, macro name}`; actual tokens keep their own `loc`.
4. Depth > 256 → `E_OPEN_DEPTH`. Output > 4 000 000 tokens → `E_OPEN_SIZE`.
5. A macro is usable only after its description has been passed; an earlier call is left alone and fails later as an undeclared procedure.

- [ ] **Step 1: Write the failing tests** in `tests/test_expand.c`

```c
#define SEL "открытая процедура выборка(P,Q); начало i:=P; Q; S:=A[i] конец; "
TEST(book_example) {                                   /* KR72 p. 34 */
    CHECK_STR(t_expanded(P(SEL "выборка(i−1, i<1? да Г); стоп")),
              "начало ; i := i − 1 ; i < 1 ? да Г ; S := A [ i ] ; стоп конец *");
}
TEST(actual_splitting) {
    CHECK_STR(t_expanded(P("открытая процедура m(X,Y); начало X; Y конец; m(B[i,j]:=1, (50,2500,0,0); x:=1)")),
              "начало ; B [ i , j ] := 1 ; ( 50 , 2500 , 0 , 0 ) ; x := 1 конец *");
}
TEST(no_params_and_position) {
    CHECK_STR(t_expanded(P("открытая процедура m; начало x:=1 конец; L: m; y:=m")),
              "начало ; L : x := 1 ; y := m конец *");
}
TEST(nested_call_in_actual) {
    CHECK_STR(t_expanded(P("открытая процедура a(X); начало X конец; открытая процедура b; начало z:=2 конец; a(b)")),
              "начало ; ; z := 2 конец *");
}
TEST(inner_description_defined_on_expansion) {
    CHECK_STR(t_expanded(P("открытая процедура o; начало открытая процедура n; начало q:=1 конец конец; o; n")),
              "начало ; ; q := 1 конец *");
    CHECK_STR(t_expanded(P("открытая процедура o; начало открытая процедура n; начало q:=1 конец конец; o; o")), "E_DUP_NAME");
}
TEST(errors) {
    CHECK_STR(t_expanded(P("открытая процедура r; начало r конец; r")), "E_OPEN_DEPTH");
    CHECK_STR(t_expanded(P(SEL "выборка(1)")), "E_OPEN_ARITY");
    CHECK_STR(t_expanded(P(SEL "выборка(1, x:=2")), "E_OPEN_SYNTAX");
    CHECK_STR(t_expanded(P("открытая процедура o(X); начало открытая процедура n; начало X конец конец")), "E_OPEN_FORMAL_IN_INNER");
    CHECK_STR(t_expanded(P("открытая процедура m; начало конец; открытая процедура m; начало конец")), "E_DUP_NAME");
}
TEST(expansion_locations) {
    Arena *a = arena_new(); Diag d = {0}; Translation t;
    const char *src = "начало открытая процедура m; начало x:=1 конец;\nm конец*";
    CHECK(translate(a, &d, profile_find("portable-45"), src, strlen(src), false, STAGE_EXPAND, &t));
    Token x = t.expanded.tokens.data[2];                       /* начало ; x … */
    CHECK(x.loc.line == 1 && x.loc.exp != 0 && d.exps.data[x.loc.exp].call.line == 2);
    arena_free(a);
}
```

- [ ] **Step 2: Run `make test T=expand`** — expected: build fails, `expand.h` missing.
- [ ] **Step 3: Implement** `expand_open` and wire `STAGE_EXPAND`.
- [ ] **Step 4: Run `make test T=expand`** — expected: `7 tests, 0 failures`.
- [ ] **Step 5: Commit** — `git commit -m "feat: non-hygienic open-procedure expansion with source maps"`.

---

### Task 4: AST and parser

**Files:**
- Create: `src/ast.h`, `src/parser.c`, `tests/test_parser.c`
- Modify: `src/translate.[ch]` (add `STAGE_PARSE`, field `Program *ast`), `tests/helpers.[ch]`

**Interfaces:**
- Consumes: `Expanded.tokens`, `Profile.word_bits`, `name_key`.
- Produces (all names are `name_key` results; compare with `strcmp`):

```c
typedef struct { bool is_num; uint64_t num; const char *name; SrcLoc loc; } Atom;
typedef struct { Atom a, b; TokKind op; } IndexExpr;            /* op: T_EOF (a only), T_PLUS, T_MINUS */
typedef enum { PR_NUM, PR_CODE, PR_REF } PrimKind;
typedef struct { PrimKind kind; uint64_t num; const char *name;  /* PR_CODE: code-name key */
                 int nidx; IndexExpr idx[2]; SrcLoc loc; } Primary;
typedef enum { EX_PRIM, EX_BIN, EX_SHIFT, EX_ADDR } ExprKind;
typedef struct { ExprKind kind; TokKind op; Primary a, b; uint64_t count; } Expr;  /* EX_BIN: a op b; EX_SHIFT: a op count; EX_ADDR: a */
typedef struct { unsigned nbits; uint64_t mask, lo, hi; bool simple; } CodeSet;    /* mask: 1 = compared bit; lo, hi already masked */
typedef enum { ST_EMPTY, ST_ASSIGN, ST_GOTO, ST_COND, ST_STOP, ST_CONST, ST_CODE,
               ST_WORD, ST_LIST, ST_WORDLIST, ST_PROC, ST_CALL, ST_MACHINE } StmtKind;
typedef struct Stmt Stmt;
typedef struct { Stmt *data; size_t len, cap; } StmtVec;
struct Stmt {
    StmtKind kind; const char *label; SrcLoc loc, label_loc;     /* label NULL if none */
    const char *name; SrcLoc name_loc;       /* declared name, call target, jump target (ST_GOTO, ST_COND) */
    Primary dst; Expr expr;                  /* ST_ASSIGN */
    Primary lhs, rhs; TokKind relop;         /* ST_COND; for T_IN/T_NOTIN rhs.kind == PR_CODE */
    uint64_t value;                          /* ST_CONST */
    CodeSet code;                            /* ST_CODE */
    unsigned nwidths, widths[48];            /* ST_WORD, ST_WORDLIST fields; ST_LIST: widths[0] = element width */
    Atom length;                             /* ST_LIST, ST_WORDLIST */
    Atom *formals; size_t nformals; StmtVec body;   /* ST_PROC (closed only) */
    Primary *args; size_t nargs;             /* ST_CALL */
    TokenVec raw;                            /* ST_MACHINE: tokens between the parentheses */
};
typedef struct { StmtVec stmts; } Program;
Program *parse(Arena *, Diag *, const Profile *, TokenVec, bool strict);
/* helpers.h */
Program *t_parse(const char *src);           /* portable-45; NULL on failure */
```

Parsing rules (LS App. A, with these resolutions):
- Program: `T_BEGIN stmts T_END T_STAR T_EOF`. Anything after `T_STAR` → `E_TRAILING`. Every other violation → `E_SYNTAX`.
- Statement start: `name T_COLON` is a label (one per statement). Then by first token: `T_GOTO`, `T_STOP`, a describer keyword, `T_CLOSED`, `T_LPAREN` (machine command: collect tokens to the matching `)`), `T_SEMI`/`T_END` (empty). Otherwise parse a primary, then: `T_ASSIGN` → assignment (primary must be `PR_REF`); a comparison or membership operator → conditional `primary relop primary ? да name`; `T_LPAREN`, `T_SEMI` or `T_END` → call (primary must be a bare name; arguments are primaries). A leftover `T_OPEN` → `E_SYNTAX`.
- Expression: exactly the five `expression` alternatives of App. A; a second operator is `E_SYNTAX`.
- Decimal literal > 2^word_bits − 1 → `E_NUM_RANGE`.
- Describers `T_WORD`, `T_LIST`, `T_CONST`, `T_CODE` (singular or plural spelling) take one or more comma-separated tails; each tail becomes its own `Stmt`, the label goes on the first. `T_LIST T_WORDS_OF` starts word lists.
- `константа name = bits`: either consecutive `T_NUMBER` tokens whose digits are all `0`/`1` (concatenated, read as binary), or one `T_QUOTED` of octal digits and spaces. Other digits → `E_BAD_BITS` with message `constant bits are binary; write octal in quotes, e.g. '23'`. More than word_bits bits of value → `E_WIDTH`.
- `код 'name' = pattern [: pattern]`: a pattern is consecutive `T_NUMBER` (0/1 digits only) and `T_STAR` tokens. Violations of LS §4.3 (different lengths, wildcards in different positions, masked low > masked high) → `E_CODE_RANGE`; non-binary digit → `E_BAD_BITS`; longer than word_bits → `E_WIDTH`. `simple` = no range and no wildcard. For a single pattern `lo == hi`.
- Field and element widths are stored as written; range checks are Task 5's.

- [ ] **Step 1: Write the failing tests** in `tests/test_parser.c`

```c
TEST(example_7_12) {
    Program *p = t_parse("начало i:=0; s:=0; М1: i:=i+1; s:=s+i; i<10? да М1; стоп конец*");
    CHECK(p->stmts.len == 6);
    Stmt *s = &p->stmts.data[2];
    CHECK_STR(s->label, "М1"); CHECK(s->kind == ST_ASSIGN && s->expr.kind == EX_BIN && s->expr.op == T_PLUS);
    CHECK(p->stmts.data[4].kind == ST_COND && p->stmts.data[4].relop == T_LT && p->stmts.data[4].rhs.num == 10);
}
TEST(constants) {
    CHECK(t_parse(P("константа a=10 011"))->stmts.data[0].value == 19);
    CHECK(t_parse(P("константа c='23'"))->stmts.data[0].value == 19);
    CHECK(t_parse(P("x:=012"))->stmts.data[0].expr.a.num == 12);
    CHECK(t_err(P("константа N=128"), "portable-45", STAGE_PARSE) == E_BAD_BITS);
    CHECK(strstr(t_msg(), "binary") != NULL);
    CHECK(t_err(P("константа c='89'"), "portable-45", STAGE_PARSE) == E_BAD_BITS);
    CHECK(t_err(P("x:=35184372088832"), "portable-45", STAGE_PARSE) == E_NUM_RANGE);   /* 2^45 */
}
TEST(codes) {
    CodeSet r = t_parse(P("код 'ц'=0100:1101"))->stmts.data[0].code;
    CHECK(r.nbits == 4 && r.mask == 15 && r.lo == 4 && r.hi == 13 && !r.simple);
    CodeSet w = t_parse(P("код 'пм'=10**"))->stmts.data[0].code;
    CHECK(w.mask == 12 && w.lo == 8 && w.hi == 8 && !w.simple);
    CHECK(t_parse(P("код '+'=1010"))->stmts.data[0].code.simple);
    CHECK(t_err(P("код 'a'=01:011"), "portable-45", STAGE_PARSE) == E_CODE_RANGE);
    CHECK(t_err(P("код 'a'=1*:11"), "portable-45", STAGE_PARSE) == E_CODE_RANGE);
    CHECK(t_err(P("код 'a'=1101:0100"), "portable-45", STAGE_PARSE) == E_CODE_RANGE);
}
TEST(declarations) {
    Program *p = t_parse(P("Л: списки A[100×45], Б[N×9]; слово W[3:6:13:20]; список слов L[10×3:6:12:12]"));
    CHECK(p->stmts.len == 4 && p->stmts.data[1].kind == ST_LIST && p->stmts.data[1].label == NULL);
    CHECK(!p->stmts.data[1].length.is_num && p->stmts.data[1].widths[0] == 9);
    CHECK(p->stmts.data[2].nwidths == 4 && p->stmts.data[3].kind == ST_WORDLIST && p->stmts.data[3].nwidths == 4);
}
TEST(statements) {
    Program *p = t_parse(P("замкнутая процедура НОД(a,b); пояснение начало Выход: конец;"
                           " НОД(x,y); Мa:(50,2500,0,0); A[i]∈'буква'? да L; x:=L[i,j−1]; y:=↑A[2]; z:=z←2; Q"));
    Stmt *s = p->stmts.data;
    CHECK(s[0].kind == ST_PROC && s[0].nformals == 2 && s[0].body.len == 1 && s[0].body.data[0].kind == ST_EMPTY);
    CHECK(s[1].kind == ST_CALL && s[1].nargs == 2);
    CHECK(s[2].kind == ST_MACHINE && s[2].raw.len == 7);
    CHECK(s[3].kind == ST_COND && s[3].relop == T_IN && s[3].rhs.kind == PR_CODE);
    CHECK(s[4].expr.a.nidx == 2 && s[4].expr.a.idx[1].op == T_MINUS);
    CHECK(s[5].expr.kind == EX_ADDR && s[6].expr.kind == EX_SHIFT && s[6].expr.count == 2);
    CHECK(s[7].kind == ST_CALL && s[7].nargs == 0);
}
TEST(rejected_syntax) {
    static const char *bad[] = { "A:=B+C×D", "A:=A←K", "A:=(B)", "x:=A[K+1+2]", "L: M: x:=1", "P(a+b)",
                                 "x:=−1", "x+1", "12: стоп", "x:=1 y:=2" };
    for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
        char src[128]; snprintf(src, sizeof src, "начало %s конец*", bad[i]);
        CHECK(t_err(src, "portable-45", STAGE_PARSE) == E_SYNTAX);
    }
    CHECK(t_err("", "portable-45", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err("начало стоп конец", "portable-45", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err("начало стоп конец* стоп", "portable-45", STAGE_PARSE) == E_TRAILING);
}
TEST(star_alias) {
    CHECK(t_parse(P("x:=y*2; список A[4*9]")) != NULL);
    Arena *a = arena_new(); Diag d = {0}; Translation t; const char *src = P("x:=y*2");
    CHECK(!translate(a, &d, profile_find("portable-45"), src, strlen(src), true, STAGE_PARSE, &t) && d.code == E_SYNTAX);
    arena_free(a);
}
```

- [ ] **Step 2: Run `make test T=parser`** — expected: build fails, `ast.h` missing.
- [ ] **Step 3: Implement** `parse` and wire `STAGE_PARSE`.
- [ ] **Step 4: Run `make test T=parser`** — expected: `7 tests, 0 failures`.
- [ ] **Step 5: Commit** — `git commit -m "feat: AST and parser for the 1972 reference grammar"`.

---

### Task 5: Semantic checks

**Files:**
- Create: `src/sema.h`, `src/sema.c`, `tests/test_sema.c`
- Modify: `src/translate.[ch]` (add `STAGE_SEMA`, field `Sema *sema`)

**Interfaces:**
- Consumes: `Program`, `Expanded.macros`, `Profile`.
- Produces:

```c
typedef enum { SY_SCALAR, SY_CONST, SY_WORD, SY_LIST, SY_WORDLIST, SY_LABEL, SY_CLOSED, SY_OPEN } SymKind;
typedef struct {
    const char *key; SymKind kind; SrcLoc loc;
    uint32_t storage;                    /* SCALAR, WORD, LIST, WORDLIST: 0-based ordinal in creation order */
    uint64_t value;                      /* SY_CONST */
    unsigned nwidths, widths[48];        /* WORD, WORDLIST fields; LIST: widths[0] */
    const Stmt *decl;                    /* SY_CLOSED: its ST_PROC; SY_LABEL: the labelled statement */
} Symbol;
typedef struct { const char *key; CodeSet set; } CodeSym;
typedef struct { Symbol **syms; size_t nsyms; CodeSym *codes; size_t ncodes; uint32_t nstorage; } Sema;
Sema *sema_check(Arena *, Diag *, const Profile *, const Program *, const MacroName *, size_t nmacros);
const Symbol  *sema_lookup(const Sema *, const char *key);
const CodeSym *sema_code(const Sema *, const char *key);
```

Rules. Value names, labels and procedure names share one namespace (LS §2.3); code names have their own.

1. **Pre-pass:** register every macro name as `SY_OPEN` and every label (program and procedure bodies, recursively) as `SY_LABEL`. Repeats → `E_DUP_NAME`. A program name whose key has no letter → `E_BAD_NAME`.
2. **Main walk** in textual order, entering a procedure body at its description:
   - Any name beginning with `Ь`/`ь` → `E_RESERVED_NAME`.
   - A value-position name with no symbol becomes `SY_SCALAR` (creation order: destination, then right-hand side left to right, subscripts as they appear). If its look-alike skeleton (Cyrillic `АВЕКМНОРСТХаеорсух` folded to Latin `ABEKMHOPCTXaeopcyx`) equals that of an existing different key → `diag_warn(W_CONFUSABLE)` naming both.
   - Declaring a name that exists: implicit scalar → `E_USE_BEFORE_DECL`; anything else → `E_DUP_NAME`. Same for code names (`E_DUP_NAME`).
   - Reference shapes: `SY_SCALAR`, `SY_CONST` take no subscript; `SY_WORD`, `SY_LIST` 0 or 1; `SY_WORDLIST` 0, 1 or 2. Anything else, any procedure name in value position, a constant or code as assignment destination, a non-simple code as operand, `↑` applied to `PR_NUM`/`PR_CODE`/a constant → `E_KIND`.
   - `SY_LABEL` in value position → `P_LABEL_AS_DATA`, unless `profile->machine_commands` and the label's statement is `ST_MACHINE`.
   - Subscript atoms must be numbers, `SY_CONST`, `SY_SCALAR` or unsubscripted `SY_WORD` (else `E_KIND`). `IndexExpr.op != T_EOF` when `!profile->index_sum` → `P_INDEX_FORM`. A literal or constant field number outside 1…nwidths → `E_FIELD_INDEX`.
   - Widths: each > 0, word-field sum ≤ word_bits, list element width ≤ word_bits, else `E_WIDTH`. List length atom: number, `SY_CONST` or scalar-like.
   - `ST_WORDLIST` when `!profile->word_lists` → `P_WORD_LIST`. `ST_MACHINE` when `!profile->machine_commands` → `P_MACHINE_COMMAND`.
   - Shift count > word_bits → `E_SHIFT_COUNT`.
   - Code reference (`∈`, `∉`, `PR_CODE`) with no earlier `ST_CODE` → `E_UNDECLARED`.
   - `ST_PROC`: declare `SY_CLOSED`. Formals: repeated within the list → `E_DUP_NAME`; if `profile->formal_any_kind`, an unknown name becomes a scalar and an existing one must be `SY_SCALAR`/`SY_WORD`/`SY_LIST`/`SY_WORDLIST` (else `E_KIND`); otherwise the name must have no symbol yet (else `P_FORMAL`).
   - `ST_CALL`: target must already be `SY_CLOSED`, else `E_UNDECLARED` with message `procedure 'X' is not declared before this call and no library catalog is selected`. Argument count → `E_ARITY`.
   - `ST_GOTO`/`ST_COND` target not `SY_LABEL` → `E_UNDEF_LABEL`.

- [ ] **Step 1: Write the failing tests** in `tests/test_sema.c`

```c
static ErrCode S(const char *body, const char *profile) {
    char src[512]; snprintf(src, sizeof src, "начало %s конец*", body);
    return t_err(src, profile, STAGE_SEMA);
}
#define PO "portable-45"
TEST(names) {
    CHECK(S("слово A[3]; слово A[4]", PO) == E_DUP_NAME);
    CHECK(S("L: x:=1; L: стоп", PO) == E_DUP_NAME);
    CHECK(S("x:=1; слово x[3]", PO) == E_USE_BEFORE_DECL);
    CHECK(S("x:=1; x: стоп", PO) == P_LABEL_AS_DATA);
    CHECK(S("на Нет", PO) == E_UNDEF_LABEL);
    CHECK(S("Ьx:=1", PO) == E_RESERVED_NAME);
    CHECK(S("Ъx:=1", PO) == E_OK);
    CHECK(S("на 2М; 2М: стоп", PO) == E_OK);
}
TEST(declared_before_use) {
    CHECK(S("x∈'к'? да L; L: стоп", PO) == E_UNDECLARED);
    CHECK(S("ТЕКСТ(x)", PO) == E_UNDECLARED);
    CHECK(S("П; замкнутая процедура П; начало конец", PO) == E_UNDECLARED);
}
TEST(kinds) {
    CHECK(S("константа c=101; c:=1", PO) == E_KIND);
    CHECK(S("x:=1; y:=x[2]", PO) == E_KIND);
    CHECK(S("код 'м'=10**; x:='м'", PO) == E_KIND);
    CHECK(S("код '+'=1010; x:='+'", PO) == E_OK);
    CHECK(S("x:=↑5", PO) == E_KIND);
    CHECK(S("константа c=1; замкнутая процедура П(c); начало конец", PO) == E_KIND);
}
TEST(layouts) {
    CHECK(S("слово A[3:6:13:20]", PO) == E_OK);
    CHECK(S("слово A[40:6]", PO) == E_WIDTH);
    CHECK(S("слово A[0:3]", PO) == E_WIDTH);
    CHECK(S("список A[5×46]", PO) == E_WIDTH);
    CHECK(S("слово A[3:6]; x:=A[3]", PO) == E_FIELD_INDEX);
    CHECK(S("x:=x←46", PO) == E_SHIFT_COUNT);
}
TEST(procedures) {
    CHECK(S("замкнутая процедура П(a,b); начало конец; П(1)", PO) == E_ARITY);
    CHECK(S("замкнутая процедура П(a,a); начало конец", PO) == E_DUP_NAME);
    CHECK(S("список Ф[0×7]; замкнутая процедура П(Ф); начало конец", PO) == E_OK);
}
TEST(profile_m220) {
    CHECK(S("список A[4×9]; x:=A[K+1]", "m220") == P_INDEX_FORM);
    CHECK(S("список A[4×9]; x:=A[K+1]", PO) == E_OK);
    CHECK(S("список Ф[0×7]; замкнутая процедура П(Ф); начало конец", "m220") == P_FORMAL);   /* KR72 p. 30 */
    CHECK(S("список слов L[4×3:6]", "m220") == P_WORD_LIST);
    CHECK(S("список слов L[4×3:6]", "minsk22") == E_OK);
    CHECK(S("Выборка1:=1; слово Выборка2[3]", "m220") == E_USE_BEFORE_DECL);                 /* 5 significant chars */
    CHECK(S("Выборка1:=1; слово Выборка2[3]", PO) == E_OK);
    CHECK(S("12345А: стоп", "m220") == E_BAD_NAME);
}
TEST(machine_commands) {
    CHECK(S("Ма:(50,2500,0,0); Ма:=Ма+a", "m220") == E_OK);                                   /* KR72 p. 37 */
    CHECK(S("Ма:(50,2500,0,0)", PO) == P_MACHINE_COMMAND);
}
TEST(confusable_warning) {
    Arena *a = arena_new(); Diag d = {0}; Translation t;
    const char *src = "начало список А[4×9]; A:=1 конец*";      /* Cyrillic А, then Latin A */
    CHECK(translate(a, &d, profile_find(PO), src, strlen(src), false, STAGE_SEMA, &t) && d.warnings == 1);
    arena_free(a);
}
```

- [ ] **Step 2: Run `make test T=sema`** — expected: build fails, `sema.h` missing.
- [ ] **Step 3: Implement** `sema_check`, lookups, and wire `STAGE_SEMA`.
- [ ] **Step 4: Run `make test T=sema`** — expected: `8 tests, 0 failures`.
- [ ] **Step 5: Commit** — `git commit -m "feat: global symbol table, static and profile checks"`.

---

### Task 6: IR and lowering

**Files:**
- Create: `src/ir.h`, `src/ir.c`, `src/lower.c`, `tests/test_lower.c`
- Modify: `src/translate.[ch]` (add `STAGE_LOWER`, field `IrProgram *ir`)

**Interfaces:**
- Consumes: `Program`, `Sema`, `Profile`.
- Produces (the contract every backend reads; nothing in it points into the AST or `Sema`):

```c
typedef struct { bool is_cell; uint64_t v; } IxAtom;              /* literal, or static address whose cell is read */
typedef struct { IxAtom a, b; char op; } Index;                   /* op: 0 (a only), '+', '-' */
typedef enum { OPD_NONE, OPD_IMM, OPD_CELL, OPD_FIELD, OPD_ELEM, OPD_WCELL, OPD_WFIELD } OpdKind;
typedef struct {
    OpdKind  kind;
    uint64_t v;        /* IMM: value. Others: static address of the scalar, word or list header */
    uint32_t layout;   /* FIELD, WFIELD: index into layouts. ELEM: element width in bits */
    Index    ix;       /* FIELD: field number. ELEM, WCELL, WFIELD: element number */
    Index    ix2;      /* WFIELD: field number */
} Operand;
typedef struct { unsigned nfields; uint8_t shift[48], width[48]; } Layout;   /* shift: bit position of the field's lowest bit */
typedef struct { unsigned nbits; uint64_t mask, lo, hi; } IrCodeSet;
typedef enum { I_MOVE, I_BIN, I_SHL, I_SHR, I_ADDR, I_JUMP, I_BR, I_BR_IN,
               I_ALLOC, I_CALL, I_RET, I_STOP, I_TRAP } IrOp;
typedef struct {
    IrOp op;
    char sub;          /* I_BIN: + - * / & | ^   I_BR: < > = n(≠) l(≤) g(≥)   I_BR_IN: 'n' if negated, else 0 */
    Operand dst, a, b; /* I_MOVE dst←a. I_BIN dst←a sub b. I_SHL/I_SHR dst←a by aux. I_ADDR dst←address of a.
                          I_BR compares a, b. I_BR_IN tests a. I_ALLOC: dst = header cell, a = length */
    uint32_t target;   /* I_JUMP, I_BR, I_BR_IN, I_CALL: instruction index */
    uint32_t aux;      /* I_SHL/I_SHR: count. I_BR_IN: codeset index. I_ALLOC: element width, 0 = one cell per element. I_TRAP: ErrCode */
    SrcLoc loc;
} Instr;
typedef struct { const char *name; uint64_t addr; } IrSym;
typedef struct {
    const char *profile_id; unsigned word_bits, arith_bits;
    Instr *instrs; size_t ninstrs;
    Layout *layouts; size_t nlayouts;
    IrCodeSet *codesets; size_t ncodesets;
    IrSym *syms; size_t nsyms;         /* named storage in address order */
    uint64_t static_cells;             /* cells 1…static_cells are static; the heap starts at static_cells+1 */
    Expansion *exps; size_t nexps;     /* copied so runtime failures can print expansion notes */
} IrProgram;
IrProgram *lower(Arena *, Diag *, const Profile *, const Program *, const Sema *);
void ir_print(const IrProgram *, FILE *);
```

Lowering rules:
- `!profile->executable` → `P_NO_BACKEND` at location 1:1.
- Address of a storage symbol = `1 + Symbol.storage`. Call temporaries follow: T cells, T = the largest argument count of any call with ≥ 2 arguments. `static_cells = nstorage + T`.
- Field `j` (1-based) of a layout: `shift = word_bits − (w₁+…+w_j)`.
- Constants and simple codes become `OPD_IMM`. A subscript with a literal/constant field number still lowers as `OPD_FIELD` with an immediate `Index`.
- `ST_CONST`, `ST_CODE`, `ST_WORD`, `ST_EMPTY` emit nothing. `ST_LIST` → `I_ALLOC aux=width`; `ST_WORDLIST` → `I_ALLOC aux=0`.
- A label resolves to the index of the next instruction emitted.
- `ST_PROC` → `I_JUMP` past the body, the body, `I_RET`.
- `ST_CALL` with one argument → `I_MOVE formal←actual`, `I_CALL`. With n ≥ 2 → n moves into temporaries, n moves into formals, `I_CALL`.
- After the last statement: `I_TRAP aux=R_FELL_OFF_END`, located at the `конец` token.
- `ir_print`: one line per instruction: `%04zu` index, a space, then one of `move D <- A`, `bin D <- A + B` (the `sub` character between the operands), `shl D <- A 2`, `shr D <- A 2`, `addr D <- A`, `jump ->0007`, `br A < B ->0007`, `br_in A 0 ->0007` / `br_in A !0 ->0007` (codeset index, `!` if negated), `alloc D <- A 9`, `call ->0007`, `ret`, `stop`, `trap R_FELL_OFF_END`. Operand spellings: `#n` immediate, `@a` cell, `@a.f[ix]` field, `@a[ix]:w` element of width w, `@a[ix]` word-list cell, `@a[ix].f[ix2]` word-list field, `->NNNN` target; an `Index` prints as `n`, `@a`, or `x+y`/`x-y`.

- [ ] **Step 1: Write the failing tests** in `tests/test_lower.c`

```c
static IrProgram *L(const char *body) {
    static Arena *a; if (!a) a = arena_new();
    static Diag d; static Translation t; char *src = arena_alloc(a, strlen(body) + 64);
    sprintf(src, "начало %s конец*", body);
    return translate(a, &d, profile_find("portable-45"), src, strlen(src), false, STAGE_LOWER, &t) ? t.ir : NULL;
}
TEST(example_7_12) {
    IrProgram *p = L("i:=0; s:=0; М1: i:=i+1; s:=s+i; i<10? да М1; стоп");
    CHECK(p->ninstrs == 7 && p->static_cells == 2);
    CHECK_STR(p->syms[0].name, "i"); CHECK(p->syms[0].addr == 1 && p->syms[1].addr == 2);
    CHECK(p->instrs[2].op == I_BIN && p->instrs[2].sub == '+' && p->instrs[2].dst.v == 1 && p->instrs[2].b.kind == OPD_IMM);
    CHECK(p->instrs[4].op == I_BR && p->instrs[4].sub == '<' && p->instrs[4].target == 2);
    CHECK(p->instrs[5].op == I_STOP && p->instrs[6].op == I_TRAP && p->instrs[6].aux == R_FELL_OFF_END);
}
TEST(layout_and_fields) {
    IrProgram *p = L("слово A[3:6:13:20]; A[4]:=1");
    CHECK(p->layouts[0].nfields == 4 && p->layouts[0].shift[0] == 42 && p->layouts[0].shift[3] == 3 && p->layouts[0].width[2] == 13);
    CHECK(p->instrs[0].dst.kind == OPD_FIELD && !p->instrs[0].dst.ix.a.is_cell && p->instrs[0].dst.ix.a.v == 4);
}
TEST(lists) {
    IrProgram *p = L("список A[n×9]; A[k+1]:=7; список слов W[3×5:5]; x:=W[2,1]");
    CHECK(p->instrs[0].op == I_ALLOC && p->instrs[0].aux == 9 && p->instrs[0].a.kind == OPD_CELL);
    CHECK(p->instrs[1].dst.kind == OPD_ELEM && p->instrs[1].dst.layout == 9 && p->instrs[1].dst.ix.op == '+' && p->instrs[1].dst.ix.a.is_cell);
    CHECK(p->instrs[2].op == I_ALLOC && p->instrs[2].aux == 0 && p->instrs[3].a.kind == OPD_WFIELD);
}
TEST(procedures) {
    IrProgram *p = L("замкнутая процедура П(a,b); начало конец; П(x,5); стоп");
    /* 0 jump->2, 1 ret, 2 t1←x, 3 t2←5, 4 a←t1, 5 b←t2, 6 call->1, 7 stop, 8 trap */
    CHECK(p->instrs[0].op == I_JUMP && p->instrs[0].target == 2 && p->instrs[1].op == I_RET);
    CHECK(p->instrs[6].op == I_CALL && p->instrs[6].target == 1 && p->static_cells == 5);
    CHECK(p->instrs[2].dst.v == 4 && p->instrs[4].a.v == 4 && p->instrs[4].dst.v == 1);
}
TEST(codes_and_print) {
    IrProgram *p = L("код 'пм'=10**; x:=9; x∉'пм'? да Д; Д: стоп");
    CHECK(p->codesets[0].mask == 12 && p->instrs[1].op == I_BR_IN && p->instrs[1].sub == 'n' && p->instrs[1].target == 2);
    char buf[64] = {0}; FILE *f = tmpfile(); ir_print(p, f); rewind(f); fgets(buf, sizeof buf, f); fclose(f);
    CHECK_STR(buf, "0000 move @1 <- #9\n");
}
TEST(check_only_profile) { CHECK(t_err(P("стоп"), "m220", STAGE_LOWER) == P_NO_BACKEND); }
```

- [ ] **Step 2: Run `make test T=lower`** — expected: build fails, `ir.h` missing.
- [ ] **Step 3: Implement** `lower`, `ir_print`, wire `STAGE_LOWER`.
- [ ] **Step 4: Run `make test T=lower`** — expected: `6 tests, 0 failures`.
- [ ] **Step 5: Commit** — `git commit -m "feat: backend-neutral IR and lowering"`.

---

### Task 7: VM — control flow, arithmetic, closed calls

**Files:**
- Create: `src/vm.h`, `src/vm.c`, `tests/test_vm.c`
- Modify: `tests/helpers.[ch]`

**Interfaces:**
- Consumes: `IrProgram`.
- Produces:

```c
typedef struct { uint64_t memory_words, max_steps; unsigned max_call_depth; } VmOpts;
#define VM_DEFAULTS ((VmOpts){ 1u << 20, 0, 1024 })           /* max_steps 0 = unlimited */
typedef struct Vm Vm;
Vm     *vm_new(const IrProgram *, VmOpts);
ErrCode vm_run(Vm *, Diag *);            /* E_OK when I_STOP executes; otherwise diag_set(code, instr loc, …) and return the code */
bool    vm_peek(const Vm *, uint64_t addr, uint64_t *value);  /* false if out of range or undefined */
void    vm_free(Vm *);
/* helpers.h */
ErrCode t_run(const char *src, const char *names, uint64_t *vals);          /* portable-45, VM_DEFAULTS */
ErrCode t_run_with(const char *src, VmOpts, const char *names, uint64_t *vals);
/* names: comma-separated storage names; vals[i] filled via vm_peek after the run, UINT64_MAX if undefined */
```

This task implements every instruction for `OPD_IMM` and `OPD_CELL` operands, following the portable-45 table in Global Constraints. Memory is a growable `uint64_t` array plus a defined-bit array, capped at `memory_words`. `×` overflow is detected before multiplying (`a != 0 && b > max / a`).

- [ ] **Step 1: Write the failing tests** in `tests/test_vm.c`

```c
static uint64_t v[8];
TEST(example_7_12) {
    CHECK(t_run("начало i:=0; s:=0; М1: i:=i+1; s:=s+i; i<10? да М1; стоп конец*", "s,i", v) == E_OK);
    CHECK_U64(v[0], 55); CHECK_U64(v[1], 10);
}
TEST(arithmetic) {
    CHECK(t_run(P("a:=7/2; b:=12&10; c:=12∨10; d:=12⊕10; e:=9−9; стоп"), "a,b,c,d,e", v) == E_OK);
    CHECK(v[0] == 3 && v[1] == 8 && v[2] == 14 && v[3] == 6 && v[4] == 0);
    CHECK(t_run(P("x:=68719476735; y:=x+1; стоп"), "", v) == R_ARITH_RANGE);
    CHECK(t_run(P("x:=68719476736; y:=x+0; стоп"), "", v) == R_ARITH_RANGE);
    CHECK(t_run(P("x:=262144; y:=x×x; стоп"), "", v) == R_ARITH_RANGE);
    CHECK(t_run(P("x:=3; y:=x−5; стоп"), "", v) == R_NEGATIVE);
    CHECK(t_run(P("z:=0; y:=5/z; стоп"), "", v) == R_DIV_ZERO);
}
TEST(shifts) {
    CHECK(t_run(P("x:=1; a:=x←44; b:=x←45; c:=a→44; d:=x→1; стоп"), "a,b,c,d", v) == E_OK);
    CHECK_U64(v[0], 17592186044416); CHECK(v[1] == 0 && v[2] == 1 && v[3] == 0);
}
TEST(comparisons) {
    CHECK(t_run(P("x:=5; r:=0; x≥5? да А; стоп; А: r:=1; x≠5? да Б; x≤4? да Б; x>5? да Б; x=5? да В; стоп;"
                  " Б: r:=9; стоп; В: r:=2; стоп"), "r", v) == E_OK);
    CHECK_U64(v[0], 2);
}
#define IN(code, val) "код 'к'=" code "; x:=" val "; r:=0; x∈'к'? да Д; стоп; Д: r:=1; стоп"
TEST(membership) {
    CHECK(t_run(P(IN("10**", "9")), "r", v) == E_OK && v[0] == 1);
    CHECK(t_run(P(IN("10**", "12")), "r", v) == E_OK && v[0] == 0);
    CHECK(t_run(P(IN("10**", "25")), "r", v) == E_OK && v[0] == 0);       /* bits above the pattern must be zero */
    CHECK(t_run(P(IN("0100:1101", "4")), "r", v) == E_OK && v[0] == 1);
    CHECK(t_run(P(IN("0100:1101", "13")), "r", v) == E_OK && v[0] == 1);
    CHECK(t_run(P(IN("0100:1101", "14")), "r", v) == E_OK && v[0] == 0);
}
TEST(closed_calls) {
    CHECK(t_run(P("замкнутая процедура Σ(n); начало s:=0; Ц: s:=s+n; n:=n−1; n>0? да Ц конец; Σ(10); стоп"), "s,n", v) == E_OK);
    CHECK(v[0] == 55 && v[1] == 0);
    CHECK(t_run(P("замкнутая процедура П(a,b); начало конец; a:=1; b:=2; П(b,a); стоп"), "a,b", v) == E_OK);
    CHECK(v[0] == 2 && v[1] == 1);                                        /* actuals evaluated before any formal is assigned */
    CHECK(t_run(P("замкнутая процедура Р; начало Р конец; Р; стоп"), "", v) == R_CALL_DEPTH);
    CHECK(t_run(P("на В; замкнутая процедура Р; начало В: x:=1 конец; стоп"), "", v) == R_RETURN_WITHOUT_CALL);
}
TEST(termination) {
    CHECK(t_run(P("x:=1"), "x", v) == R_FELL_OFF_END);                    /* LS §7.7: no implicit stop */
    CHECK(t_run(P("x:=y+1; стоп"), "", v) == R_UNINIT);
    CHECK(t_run_with(P("М: на М"), (VmOpts){ 1u << 20, 1000, 1024 }, "", v) == R_STEP_LIMIT);
}
```

- [ ] **Step 2: Run `make test T=vm`** — expected: build fails, `vm.h` missing.
- [ ] **Step 3: Implement** the VM for immediate and whole-cell operands.
- [ ] **Step 4: Run `make test T=vm`** — expected: `7 tests, 0 failures`.
- [ ] **Step 5: Commit** — `git commit -m "feat: portable-45 VM: arithmetic, branches, closed calls"`.

---

### Task 8: VM — fields, lists, addresses, allocation

**Files:**
- Modify: `src/vm.c`
- Create: `tests/test_vm_storage.c`

**Interfaces:**
- Consumes: Task 7's VM, `Layout`, `Operand` kinds `OPD_FIELD`, `OPD_ELEM`, `OPD_WCELL`, `OPD_WFIELD`, `I_ADDR`, `I_ALLOC`.
- Produces: no new signatures.

Rules (portable-45 table), with `per = word_bits / width`:
- Element k of an `OPD_ELEM`: cell `header + (k−1)/per`, `shift = word_bits − ((k−1) % per + 1) × width`.
- `OPD_WCELL` k: cell `header + k − 1`. `OPD_WFIELD`: that cell, field by layout.
- `Index` evaluation: reading an undefined cell → `R_UNINIT`; `a − b` below zero → `R_NEGATIVE`.
- Order of checks on access: header defined (`R_UNINIT`) → k = 0 (`R_INDEX_ZERO`) → field number outside 1…nfields (`R_FIELD_INDEX`) → cell outside 1…heap top (`R_BAD_ADDRESS`) → on read, cell defined (`R_UNINIT`) → on write, value fits (`R_FIELD_OVERFLOW`).
- `I_ADDR`: `OPD_CELL`/`OPD_FIELD` → the static address; the others → the computed cell address (contents need not be defined).
- `I_ALLOC`: cells = `aux ? ⌈len/per⌉ : len`; zero → header := 0; over the limit → `R_OUT_OF_MEMORY`.

- [ ] **Step 1: Write the failing tests** in `tests/test_vm_storage.c`

```c
static uint64_t v[8];
TEST(word_fields) {                                             /* KR72 p. 12 */
    CHECK(t_run(P("слово A[3:6:13:20]; A:=0; A[4]:=1; x:=A; A[1]:=5; y:=A; z:=A[1]; i:=4; w:=A[i]; стоп"), "x,y,z,w", v) == E_OK);
    CHECK_U64(v[0], 8); CHECK_U64(v[1], 21990232555528); CHECK(v[2] == 5 && v[3] == 1);
}
TEST(field_overflow_is_not_truncation) {                        /* KR72 p. 20 */
    CHECK(t_run(P("слово A[3:6:13:2]; A:=0; A[4]:=6; стоп"), "", v) == R_FIELD_OVERFLOW);
    CHECK(t_run(P("слово A[3:6]; A:=0; i:=3; x:=A[i]; стоп"), "", v) == R_FIELD_INDEX);
}
TEST(list_packing) {                                            /* 9-bit elements: 5 per word; Ф reads raw cells */
    CHECK(t_run(P("список T[100×9]; список Ф[0×45]; T[1]:=511; T[6]:=1; Ф:=T; a:=Ф[1]; b:=Ф[2]; c:=T[1]; стоп"), "a,b,c", v) == E_OK);
    CHECK_U64(v[0], 35115652612096); CHECK_U64(v[1], 68719476736); CHECK_U64(v[2], 511);
}
TEST(addresses) {                                               /* KR72 p. 17; static cells A=1 u=2 h=3 w=4 p=5 q=6 */
    CHECK(t_run(P("список A[8×7]; u:=↑A; h:=A; w:=↑A[1]; p:=↑A[6]; q:=↑A[7]; стоп"), "u,h,w,p,q", v) == E_OK);
    CHECK(v[0] == 1 && v[1] == 7 && v[2] == 7 && v[3] == 7 && v[4] == 8);
}
TEST(redeclaration_allocates_fresh) {                           /* KR72 p. 41 */
    CHECK(t_run(P("i:=0; М: список A[4×9]; i:=i+1; i=1? да К; на Д; К: p:=A; на М; Д: q:=A; стоп"), "p,q", v) == E_OK);
    CHECK(v[0] == 5 && v[1] == 6);
}
TEST(fictitious_header_aliases) {                               /* KR72 pp. 29–30 */
    CHECK(t_run(P("список A[4×7]; список Ф[0×7]; Ф:=A; A[2]:=9; x:=Ф[2]; Ф[3]:=4; y:=A[3]; стоп"), "x,y", v) == E_OK);
    CHECK(v[0] == 9 && v[1] == 4);
}
TEST(word_lists) {
    CHECK(t_run(P("список слов L[3×5:40]; L[2]:=0; L[2,1]:=31; L[2,2]:=7; x:=L[2]; y:=L[2,1]; стоп"), "x,y", v) == E_OK);
    CHECK_U64(v[0], 34084860461063); CHECK_U64(v[1], 31);       /* 31·2^40 + 7 */
}
TEST(storage_failures) {
    CHECK(t_run(P("список A[4×9]; x:=A[1]; стоп"), "", v) == R_UNINIT);
    CHECK(t_run(P("список A[4×9]; i:=0; A[i]:=1; стоп"), "", v) == R_INDEX_ZERO);
    CHECK(t_run(P("список A[4×9]; A[1000]:=1; стоп"), "", v) == R_BAD_ADDRESS);
    CHECK(t_run(P("список A[0×7]; x:=A[1]; стоп"), "", v) == R_BAD_ADDRESS);
    CHECK(t_run(P("список A[4×9]; i:=1; j:=2; A[i−j]:=1; стоп"), "", v) == R_NEGATIVE);
    CHECK(t_run_with(P("список A[1000×45]; стоп"), (VmOpts){ 64, 0, 1024 }, "", v) == R_OUT_OF_MEMORY);
}
```

- [ ] **Step 2: Run `make test T=vm_storage`** — expected: tests fail (operand kinds unimplemented).
- [ ] **Step 3: Implement** the remaining operand kinds, `I_ADDR`, `I_ALLOC`.
- [ ] **Step 4: Run `make test`** — expected: every unit test executable reports 0 failures.
- [ ] **Step 5: Commit** — `git commit -m "feat: portable-45 VM: packed fields, lists, addresses, allocation"`.

---

### Task 9: CLI, backend registry, conformance corpus, profile document

**Files:**
- Create: `src/backend.h`, `src/backend.c`, `src/main.c`, `tests/run_corpus.sh`, `tests/corpus/**` (below), `docs/portable-45.md`, `README.md`
- Modify: `Makefile` (`make test` also runs `sh tests/run_corpus.sh build/epsilon`)

**Interfaces:**
- Consumes: `translate`, `ir_print`, `tok_name`, VM.
- Produces:

```c
typedef struct { VmOpts vm; const char **dump; size_t ndump; } RunOpts;
typedef struct {
    const char *name;
    int (*run)(const IrProgram *, const RunOpts *, FILE *out, Diag *);   /* returns the process exit code */
} Backend;
const Backend *backend_find(const char *name);     /* registry: { "vm" } */
```

CLI:

```
epsilon check  [options] FILE     translate through STAGE_SEMA; print nothing on success
epsilon run    [options] FILE     translate, execute on the selected backend
epsilon ir     [options] FILE     print the IR
epsilon tokens [--expanded] [options] FILE    one token per line: LINE:COL KIND text
epsilon --print-config [options]

--profile NAME      default portable-45
--strict-1972       reject ASCII aliases
--backend NAME      default vm
--dump A,B,…        (run) after стоп print NAME=decimal per line, in the given order; undefined cell prints NAME=<undefined>
--memory WORDS      --max-steps N
--extension ID      always fails: no extensions exist yet
```

- Unknown subcommand, option, profile, backend, extension, dump name, or unreadable file → message on stderr, exit 64.
- `run` with a non-executable profile → `P_NO_BACKEND`, exit 1.
- Warnings and failures go to stderr via `diag_print`; `--dump` output goes to stdout only when the run ends with `стоп`.
- `--print-config` prints exactly (PE §6), with ` (default)` appended to the profile line when `--profile` was not given:

```
specification: epsilon-1972-draft-0.1
profile: portable-45@0.1 (default)
extensions: (none)
services: (none)
libraries: (none)
backend: vm
```

Corpus format: `NAME.eps` plus `NAME.expect` with lines `args: …` (one, required), `exit: N` (one, required), `stdout: TEXT` (zero or more; together they are the exact stdout), `stderr: SUBSTRING` (zero or more). `run_corpus.sh BIN` runs `BIN <args> NAME.eps` for every pair, prints `FAIL group/NAME: reason` per mismatch and exits non-zero if any failed.

Corpus (each row is one pair; programs are wrapped in `начало … конец*` unless shown whole):

| File | Program body | args / exit / expectation | Source |
|---|---|---|---|
| core-1972/sum55 | LS §7.12 verbatim | `run --dump s` / 0 / `s=55` | LS §7.12 |
| core-1972/decimal-leading-zero | `x:=012; стоп` | `run --dump x` / 0 / `x=12` | p. 7 |
| core-1972/constant-binary-octal | `константа a=10 011; константа c='23'; x:=a; y:=c; стоп` | `run --dump x,y` / 0 / `x=19`, `y=19` | p. 9 |
| core-1972/code-set-not-operand | `код 'set'=10**; x:='set'; стоп` | `check` / 1 / `E_KIND` | pp. 10–11 |
| core-1972/nested-expression | `A:=B+C×D; стоп` | `check` / 1 / `E_SYNTAX` | p. 16 |
| core-1972/gcd-closed | `замкнутая процедура НОД(a,b); наибольший общий делитель начало Ц: a=b? да Выход; a>b? да М; b:=b−a; на Ц; М: a:=a−b; на Ц; Выход: конец; НОД(48,18); r:=a; стоп` | `run --dump r` / 0 / `r=6` | pp. 26–29 |
| core-1972/open-select | `список A[4×9]; открытая процедура выборка(P,Q); начало i:=P; Q; S:=A[i] конец; A[2]:=7; i:=3; выборка(i−1, i<1? да Г); Г: стоп` | `run --dump S` / 0 / `S=7` | p. 34 |
| core-1972/open-duplicate-label | `открытая процедура ц; начало М: x:=1 конец; ц; ц; стоп` | `check` / 1 / `E_DUP_NAME`, `in expansion of open procedure 'ц'` | pp. 32–35 |
| core-1972/open-label-as-formal | `открытая процедура ц(М); начало М: x:=1 конец; ц(М1); ц(М2); стоп` | `check` / 0 | pp. 32–35 |
| core-1972/library-call-unresolved | `ТЕКСТ(x); стоп` | `check` / 1 / `E_UNDECLARED`, `no library catalog` | pp. 35–36 |
| core-1972/reserved-prefix | `Ьx:=1; стоп` | `check` / 1 / `E_RESERVED_NAME` | p. 36 |
| profile-portable-45/word-fields | Task 8 `word_fields` program | `run --dump x,y,z` / 0 / `x=8`, `y=21990232555528`, `z=5` | p. 12 |
| profile-portable-45/list-addresses | Task 8 `addresses` program | `run --dump u,h,w,p,q` / 0 / `u=1`, `h=7`, `w=7`, `p=7`, `q=8` | pp. 13–17 |
| profile-portable-45/list-redeclare | Task 8 `redeclaration_allocates_fresh` program | `run --dump p,q` / 0 / `p=5`, `q=6` | p. 41 |
| profile-portable-45/field-overflow | `слово A[3:6:13:2]; A:=0; A[4]:=6; стоп` | `run` / 2 / `runtime failure[R_FIELD_OVERFLOW]` | p. 20 |
| profile-portable-45/no-implicit-stop | `A:=1` | `run --dump A` / 2 / `R_FELL_OFF_END`, empty stdout | pp. 7, 22 |
| profile-portable-45/step-limit | `М: на М` | `run --max-steps 1000` / 2 / `R_STEP_LIMIT` | PE §2 |
| profile-portable-45/machine-command | `(50,2500,0,0); стоп` | `check` / 1 / `profile error[P_MACHINE_COMMAND]` | PE §7 |
| profile-m220/index-sum | `список A[4×9]; x:=A[K+1]; стоп` | `check --profile m220` / 1 / `profile error[P_INDEX_FORM]` | p. 13 |
| profile-m220/formal-list-header | `список Ф[0×7]; замкнутая процедура П(Ф); начало конец; стоп` | `check --profile m220` / 1 / `P_FORMAL` | p. 30 |
| profile-m220/machine-command | `Ма:(50,2500,0,0); Ма:=Ма+a; стоп` | `check --profile m220` / 0 | p. 37 |
| profile-m220/not-executable | `стоп` | `run --profile m220` / 1 / `P_NO_BACKEND` | PE §7 |
| negative-feature-tests/line-comment | `x:=1; // note` + newline + `стоп` | `check` / 1 / `E_SYNTAX` | LS §3.6 |
| negative-feature-tests/negative-literal | `x:=−1; стоп` | `check` / 1 / `E_SYNTAX` | PE §4.1 |
| negative-feature-tests/strict-alias | `x:=5; y:=x-1; стоп` | `check --strict-1972` / 1 / `E_ALIAS_IN_STRICT` | LS §3.3 |
| negative-feature-tests/unknown-extension | `стоп` | `check --extension signed-integers@0.1` / 64 / `unknown extension` | PE §3 |

- [ ] **Step 1: Write the corpus files and `tests/run_corpus.sh`.**
- [ ] **Step 2: Run `make test`** — expected: unit tests pass, corpus step fails because `build/epsilon` has no `main`.
- [ ] **Step 3: Implement** `backend.c` (the `vm` backend: `vm_new`, `vm_run`, dump or `diag_print`, exit code) and `main.c`.
- [ ] **Step 4: Write `docs/portable-45.md` and `README.md`.** `docs/portable-45.md` reproduces the "portable-45@0.1 decisions" and "Source adapter" tables from this plan under the heading note "Choices of the portable-45@0.1 profile. None of this is a claim about historical EPSILON." and adds one section listing what the three historical profiles check and that they do not execute. `README.md`: build command, the CLI synopsis above, the LS §7.12 example with its `run --dump s` invocation, links to both specs and the profile document.
- [ ] **Step 5: Run `make test`** — expected: all unit tests pass and the corpus runner prints `26 passed, 0 failed`.
- [ ] **Step 6: Run `make && ./build/epsilon --print-config`** — expected: the six lines shown above.
- [ ] **Step 7: Commit** — `git commit -m "feat: epsilon CLI, vm backend, conformance corpus, portable-45 contract"`.
