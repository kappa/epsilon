# English keywords and header words: design

**Status: approved by Alex, 2026-11-21.**

## Intent

The authors' 1973 listings (PR74 pp. 426–434) are written with English
keywords. Alex wants the translator to read English keywords, and a program
to be writable in ASCII, without adding complexity.

## Decisions already made (Alex, 2026-11-21)

- English keywords are supported, and with them English header words.
- No mode: every spelling is accepted anywhere.
- A file that mixes Russian and English spellings translates, with a
  warning.
- The English header words below.
- English or ASCII names for machines, features and libraries are out for
  now: `ФЭСМ`, `Эпсилон-1972`, `строки`, `Катунь` and its procedures keep
  their only spelling.

## Approaches

| | | Verdict |
|---|---|---|
| **Several spellings, no mode** | Each keyword and header word has a Russian and an English spelling, accepted anywhere, as operators already have ASCII aliases | **Chosen**: a few table rows, no parser state |
| Explicit English or ASCII mode | A flag or header entry switches the keyword table | Rejected: the mode must be known before the header is read and carried per file |
| Mode guessed per file | The first keyword fixes the file's language | Rejected: same state, plus a guessing rule |

## Design

### Keywords

| Russian | English |
|---|---|
| `начало` | `begin` |
| `конец` | `end` |
| `стоп` | `stop` |
| `на` | `goto` |
| `да` | `yes` |
| `слово`, `слова` | `word` |
| `список`, `списки` | `vector` |
| `список слов` | `vector of words` |
| `константа`, `константы` | `const` |
| `код`, `коды` | `code` |
| `процедура` | `procedure` |
| `замкнутая` | `closed` |
| `открытая` | `open` |

- These are the spellings of LS Appendix E, checked against the ESEL
  sources: every one occurs there as a keyword. The sources also print
  `closed proc` once; `proc` is not accepted (Alex: one spelling, for
  consistency), and the extract writes `procedure`.
  No English plurals: the sources have none, and `vector a[…], b[…]`
  already works with the singular.
- The English words in the table are **reserved in every program**, like
  the Russian ones. A program that uses one as a name must rename it.
- `of` and `words` are **not reserved**. They are read as part of
  `vector of words` only directly after `vector`. The ESEL interpreter has a
  vector named `f of val`, so `of` must stay free for names.
- **Mixed spellings.** A file whose keywords and header words are not all
  Russian or all English translates, with the new warning
  `W_MIXED_KEYWORDS`: once per file, at the first word in the other language
  than the file's first, naming both. Each needed file is judged on its own.
  Operators do not count.
- The program still ends with `*` after the final `end`/`конец`. The
  listings' `end;` is adapted in extracts.
- The free text after a closed-procedure header (LS §3.6) ends at `начало`
  or `begin`, whichever comes first.
- `--strict-1972` rejects an English keyword after `начало` with
  `E_ALIAS_IN_STRICT`, as it rejects an ASCII operator.
- Messages keep naming the Russian spelling (`expected 'начало'`).
- `x` is not an alias for `×`; it is a name. `*` is the ASCII spelling.

### Header words

| Russian | English |
|---|---|
| `язык` | `language` |
| `машина` | `machine` |
| `описание`, `описания` | `description`, `descriptions` |
| `библиотека` | `library` |
| `нужно` | `needs` |

Header words stay unreserved after `начало`/`begin`, as today. The header
ends at the first `начало` or `begin`.

### Result

A program using only ASCII names, the default machine and no library is
fully ASCII:

```
language Эпсилон-1972;   ← optional; the one non-ASCII name left
begin
    vector a[10*9];
    i := 0;
k:  i := i+1; a[i] := i; i < 10 ? yes k;
    stop
end*
```

### What changes

- `src/diag.h`: `W_MIXED_KEYWORDS`.
- `src/lexer.c`: keyword rows; `vector of words`; the annotation scan; the
  strict check.
- `src/header.c`: header-word rows; the header's end.
- Documents: the alias list in `docs/fesm.md`, `docs/program-header.md`,
  `README.md`, `AGENTS.md` ("Source text"), and a row in `docs/upstream.md`
  (LS Appendix E is informative and requires no translator to accept both
  forms; this one does).
- Tests: lexer and header unit tests; one corpus program in English; the
  PR74 extracts keep their English keywords instead of being converted.

## Left to the builder

- How `vector of words` becomes the two tokens the parser expects.
- Where the mixed-spelling check lives, given that header words are
  recognised after lexing.
