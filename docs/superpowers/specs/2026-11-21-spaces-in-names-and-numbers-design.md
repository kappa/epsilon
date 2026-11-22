# Spaces inside names and numbers: design

**Status: approved by Alex, 2026-11-21.**

## Intent

Both historical sources write names and numbers with spaces inside: `S лев`,
`id list`, `f of val`, `50 000`, `(210 026 222 141 120)`. The translator
rejects them. Alex wants them read as the authors wrote them, in the ALGOL 60
way, at low cost.

## Decisions already made (Alex, 2026-11-21)

- Spaces inside names and inside numbers are accepted.
- They are **insignificant**, as in ALGOL 60 (Revised Report §2.3): `id list`,
  `idlist` and `i dlist` are one name. The ESEL interpreter itself declares
  `vel tag` and uses `v el tag`.
- Keywords stay reserved words with no marking. So a name cannot contain a
  keyword: `код символа`, `длина слова`, `end tag` do not work.

## Approaches

| | | Verdict |
|---|---|---|
| **Join tokens in one pass** | After the header is split off and before open procedures expand, adjacent name parts become one name and adjacent numbers one number | **Chosen**: parser, checker and expander see ordinary tokens |
| Teach the parser | Every place that expects a name or number accepts several tokens | Rejected: the expander works on tokens before the parser and would need the same rule again |
| Mark keywords (stropping) | Lifts the keyword limit | Rejected: the complexity Alex wants to avoid |

## Design

### The rule

In the program text (from `начало`/`begin` on), of every file:

- A name absorbs every name and number token that follows it directly.
  `t 4` is `t4`; `q 9 a` is `q9a`.
- A number directly followed by a number is one number, its digits written
  together: `50 000` is 50000, `001 010` keeps its leading zeros.
- A number followed by a name stays two tokens, an error as today.
- Line breaks count as spaces (LS §3.2).
- Quoted codes and strings are not touched.

The header is exempt: `нужно строки` is two words, and a name in the header
cannot contain spaces.

`vector of words` is recognised before joining, so directly after `vector`
the words `of words` are always the keyword phrase. *(This amends the
English-keywords design.)*

### Identity and display

- Two spellings are the same name when they are equal with the spaces
  removed. A machine's significant-character limit counts the name without
  spaces: on `М220`, `id list` is `idlis`.
- Messages and `--dump` output show a name joined, without its spaces
  (`idlist`). `--dump "id list"` and `--dump idlist` both find it. *(Alex,
  2026-11-21, after planning showed that keeping the written form means
  carrying a second spelling through every symbol and message.)*
- `epsilon tokens FILE` shows the lexer's tokens, before joining;
  `tokens --expanded` shows them joined.

### Warnings

Joining is always done; two cases also warn.

| Code | Fires when |
|---|---|
| `W_JOINED_NAME` | A name written with spaces comes into existence by being read: it is not declared, not a label, and its first use is not the left side of an assignment |
| `W_JOINED_NUMBER` | The digits are not grouped in threes: a group after the first is not exactly three digits, or the first is longer than three |

| Source | `W_JOINED_NAME`? |
|---|---|
| `con 1 : …` and `yes con 1` | no: a label |
| `vector id 1 […]`, a formal, a procedure name | no: declared |
| `t 4 := 5;`, `S лев := 0;` | no: an assignment |
| `x := t 4;` or `x := a b;` with no such name yet | yes |
| `x := t 4;` where `t4` exists | no |

`50 000`, `10 001 000`, `210 026 222 141 120` are silent; `1 2`, `12 34`,
`1234 567` give `W_JOINED_NUMBER`.

- The ESEL labels (`con 1`, `id 3`) therefore stay as printed in our
  extracts.
- A syntax error at a keyword that directly follows a name adds the note
  that a name cannot contain a keyword.
- Not caught: `t 4` typed for `t + 4` when `t4` exists; `a b := 1`;
  `A[1 234]`.

### Other rules

- Allowed under `--strict-1972`: the 1972 manual prints such names.
- Data words: `(210 026 222 141 120)` reaches the data-word reader as one
  number, so that design needs no change.
- LS §3.2 leaves spacing inside names to the implementation; a row in
  `docs/upstream.md` records our choice.

### What changes

- A joining pass on each file's program tokens, called from where the
  header is split off.
- Name comparison ignores spaces wherever names are compared: the name key
  in `src/sema.c`, the expander's text comparisons, `--dump` lookup.
- `src/diag.h`: `W_JOINED_NAME`, `W_JOINED_NUMBER`.
- Documents: `docs/fesm.md` (source text), `docs/program-header.md` (the
  exemption), `docs/upstream.md`, `README.md`, `AGENTS.md`.
- Tests: unit tests for the pass and for each rule above; corpus programs
  from KR72 listing 10 (`S лев`, `S прав`) and from the ESEL sources
  (`id list`, `vel tag`/`v el tag`).

## Left to the builder

- Nothing of substance; the joined token's text is the joined name.
