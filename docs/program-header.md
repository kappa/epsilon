# The program header

**Status: draft 0.1, not implemented.** Nothing here is a claim about
historical EPSILON. "LS" is `EPSILON-Language-Specification-v0.1.md` and "PE"
is `EPSILON-Profiles-and-Extensions-v0.1.md`.

The program header is how one source file states which language revision and
profile it is written for, and which extensions, services and libraries it
needs. PE §6 refers to this
document for the mechanism. Command-line options remain and
are described in [Command line](#command-line).

```
язык 'epsilon-1972-draft-0.1';
машина 'portable-45@0.1';
описание 'сумма чисел из входного файла';
нужно 'aoc-io@0.1', 'signed-integers@0.1', 'hash-fixed@0.1';
начало
    …
конец*
```

## Principles

1. **The 1972 language is untouched.** A program is still `начало … конец*`
   (LS §1). The header stands before it and adds no token, keyword or
   statement to the program text.
2. **Annotation, given structure.** LS §3.6 lets explanatory text stand
   between a closed procedure's header and its `начало`, with no effect and
   without the token `начало`. The program header extends that position by
   analogy to the program itself. The analogy is ours; the 1972 manual does
   not describe text before a program's `начало`.
3. **Must-understand.** Nothing in a header is ever skipped. An entry, item or
   identifier the translator does not know is a translation error. A
   misspelled header can therefore never silently change what a program means.
4. **One form.** Every entry has the same shape, so a future pragma or import
   is a new word or a new item, never new syntax.
5. **A file with no header means what it meant before headers existed.**

## Position and extent

The header is every token before the first `начало` token of the file. It
ends at that token, which also begins the program. Consequently:

- The token `начало` cannot appear in a header. Inside a quoted text it is
  not a token and is allowed.
- Nothing after the first `начало` can alter the selection.
- A file whose first token is `начало` has an empty header.

## Lexical rules

The header is read by the same lexer as the program, under the same source
encoding (UTF-8, LS §3.1) and the same whitespace rules (LS §3.2). It uses
four kinds of token already present in the language:

| Token | Example | Rule |
|---|---|---|
| word | `язык`, `нужно` | A value name (LS §3.5) |
| number | `2` | Unquoted decimal (LS §3.4) |
| quoted text | `'aoc-io@0.1'` | Single quotes, as a code name (LS §3.5); may not span lines |
| punctuation | `;` `,` `=` | |

Any other token in a header is an error.

Header words are compared whole, by exact code point, in lower case. The
profile's significant-prefix rule (LS §3.5) does not apply to them: the
header is read before the profile is known.

Header words are **not reserved words.** `язык` or `нужно` after `начало` is
an ordinary name.

## Grammar

```
file    = header program
header  = { entry }
entry   = word item { "," item } ";"
item    = atom [ "=" atom ]
atom    = word | number | quoted
```

The first word of an entry names the entry. Every entry ends with `;`,
including the last one before `начало`.

An entry word written in the plural denotes the same entry as its singular,
as with `список` / `списки` in the language (LS §3.3). Each entry's
specification lists its accepted spellings.

The `name = value` item form is not used by any entry in this draft. It is
part of the grammar so that later entries can take named settings without a
grammar change.

## Entries

Entries are of two sorts: those that say what the program **is**, and the one
that says what it **needs**.

### What the program is

| Word | Plural | Items | Meaning |
|---|---|---|---|
| `язык` | | exactly one quoted specification id | The language specification the source is written against |
| `машина` | | exactly one quoted profile id | The execution profile (PE §1.2) |
| `описание` | `описания` | one or more quoted texts | A description of the program for human readers. No effect on translation or execution |

### What the program needs

| Word | Items | Meaning |
|---|---|---|
| `нужно` | one or more quoted feature ids | The program depends on these features |

A feature is an extension (PE §1.3), a service or a library (PE §1.4). The
source does not say which: the kind is a fact about the feature, recorded in
the translator's feature table, and reported by `--print-config`.

All three kinds therefore share **one namespace**: no two features have the
same name, whatever their kinds (PE §6).

### Rules common to all

- **Order.** Entries may come in any order, except that `язык`, if present,
  is the first entry. A future revision of this document may then change the
  rules for everything that follows it.
- **Repetition.** `язык` and `машина` appear at most once. `описание` and
  `нужно` may repeat, and their items accumulate.
- **Duplicates.** Naming the same feature twice is an error, whether the two
  mentions carry the same version, different versions or none.
- **Descriptions.** `описание` is an entry like the others: it must be
  spelled correctly and its items must be quoted texts. Only the content of
  the quotes is free.

### Identifiers

A specification id is the bare revision string, for example
`epsilon-1972-draft-0.1`.

A profile or feature id is `name` or `name@version`, for example `aoc-io` or
`aoc-io@0.1`.

- `name@version` selects exactly that version; a translator that does not
  provide it rejects the program.
- `name` alone selects the version the translator provides. If it provides
  several, it selects its documented default for that name.

A program that names versions means the same thing under every translator
that accepts it. A program that omits them may change meaning when the
translator is upgraded; `--print-config FILE` shows which versions were
chosen.

## Resolution

The translator builds one *resolved configuration* (PE §6) from the header
and the command line, then checks it. Each of these is a translation error:

| Condition | PE reference |
|---|---|
| An unknown entry word, or an entry given items of the wrong kind or number | |
| An unknown specification, profile or feature id | §3 |
| A known id at a version the translator does not provide | §3 |
| A feature whose declared dependencies are not all selected. Dependencies are never enabled implicitly | §3 |
| Two selected features that declare a conflict | §3 |
| A feature that does not support the selected profile | §3 |

Defaults, when neither the header nor the command line says otherwise:

- Specification: the one the translator implements.
- Profile: `portable-45`, reported as the default (PE §6).
- Features: none.

The resolved configuration is fixed before the program's first token is
parsed. Extensions may therefore change how the program text is lexed and
parsed, but never how the header is.

## Command line

| Option | Effect |
|---|---|
| `--profile ID` | Selects the profile |
| `--need ID` | Adds a feature, of any kind. Replaces the present `--extension` option |
| `--strict-1972` | Rejects any non-empty header |
| `--print-config FILE` | Prints the resolved configuration for that file |

Options and header are merged:

- Features from both are combined. Naming a feature in both places is not an
  error if the two mentions agree.
- Two mentions agree if they carry the same version, or if at least one
  carries none; the explicit version, if any, is the one selected.
- A profile, or a feature version, given in both places with different
  explicit values is an error. The command line never overrides the source.
  To check a program against another profile, change or remove its
  `машина` entry.

The id forms accepted by the options are those of the header.

## Diagnostics

Header errors are reported like any other, at the line and column of the
offending token; lines are counted from the top of the file, header included.

Proposed codes (names are provisional):

| Code | When |
|---|---|
| `E_HEADER_SYNTAX` | Malformed entry, unexpected token, missing `;` |
| `E_HEADER_UNKNOWN` | Unknown entry word, or items the entry does not accept |
| `E_HEADER_DUP` | `язык` or `машина` repeated; a feature named twice |
| `E_HEADER_ORDER` | `язык` is not the first entry |
| `E_HEADER_IN_STRICT` | A header under `--strict-1972` |
| `E_FEATURE_UNKNOWN` | Unknown id, or unknown version of a known id |
| `E_FEATURE_DEPENDENCY` | A dependency is not selected |
| `E_FEATURE_CONFLICT` | Conflicting features, a profile a feature does not support, or header and command line disagree |

## Compatibility

- A translator that predates this document rejects any header at its first
  token. This includes the `epsilon` translator before headers are
  implemented, and any strict 1972 translator. No header can be "ignored" by
  them.
- From this version on, every translator can at least *parse* any future
  header, because the entry form is fixed. Whether it accepts the header
  depends on knowing every entry word and id in it.
- A source that needs no feature should carry no header, so that it stays
  acceptable to a translator without header support.

## Examples

Valid:

```
машина 'portable-45@0.1'; нужно 'aoc-io@0.1';
начало стоп конец*
```

```
описание 'сумма чисел от 1 до 10';
нужно 'aoc-io';
начало стоп конец*
```

Each of these is an error:

```
нужно 'aoc-io@0.1'                    missing ";"                 E_HEADER_SYNTAX
нужна 'aoc-io@0.1';                   unknown entry word          E_HEADER_UNKNOWN
нужно 'aoc-oi@0.1';                   unknown feature             E_FEATURE_UNKNOWN
нужно aoc;                            not a quoted id             E_HEADER_UNKNOWN
машина 'm220@0.1'; язык '…';          язык is not first           E_HEADER_ORDER
нужно 'aoc-io@0.1', 'aoc-io';         named twice                 E_HEADER_DUP
описанее 'решение задачи 1';          unknown entry word          E_HEADER_UNKNOWN
описание решение;                     not a quoted text           E_HEADER_UNKNOWN
```

## Decisions

| Question | Decision |
|---|---|
| May `@version` be omitted? | Yes. A bare name selects the translator's version |
| Command line against header | Disagreement is an error; the command line never overrides the source |
| Latin spellings of entry words | No. Cyrillic only, one spelling per word (plus its plural) |
| Free-text description | Yes, through the `описание` entry |
| Separate entries per kind of dependency | No. One entry, `нужно`, and one namespace for extensions, services and libraries |

## Open questions

1. **Local library files.** `нужно` selects a named feature from the
   translator's table. Including a source file by path is not covered. It
   belongs to the design of the library mechanism and would be a new entry
   word, which this format allows without change.
2. **Records.** How the resolved configuration is carried into the IR and
   printed by `--print-config` is left to the implementation design.
