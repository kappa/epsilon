# The program header

**Status: 0.2, implemented.** The one built-in feature is the
extension `строки` (`docs/strings.md`); any other name is looked for as a
file, and the one library that comes with the translator is `Катунь`
(`docs/katun.md`, `lib/Катунь.eps`). Nothing here is a claim about
historical EPSILON. "LS" and "PE" are the upstream documents named in
`docs/upstream.md`.

The program header is how one source file states which language and machine
it is written for, and which extensions, services and libraries it needs.
It takes the place of the manifest that PE §6 proposes. Command-line options
remain and are described in [Command line](#command-line).

```
описание "сумма чисел от 1 до 10";
нужно Катунь, строки;
начало
    …
конец*
```

**Every entry is optional and has a default.** Most programs leave out the
language and the machine, so a typical header is short: what the program is
about, and what it needs. Written out in full, the same header is:

```
язык Эпсилон-1972;
машина ФЭСМ-4;
описание "сумма чисел от 1 до 10";
нужно Катунь-1, строки;
начало
    …
конец*
```

`ФЭСМ` (фиктивная электронная счётная машина, "fictitious electronic
computing machine", after БЭСМ) is the machine formerly called `portable-45`.

## Principles

1. **The 1972 language is untouched.** A program is still `начало … конец*`
   (LS §1). The header stands before it and adds no token, keyword or
   statement to the program text.
2. **Annotation, given structure.** LS §3.6 lets explanatory text stand
   between a closed procedure's header and its `начало`, with no effect and
   without the token `начало`. The program header extends that position by
   analogy to the program itself. The analogy is ours; the 1972 manual does
   not describe text before a program's `начало`.
3. **Must-understand.** Nothing in a header is ever skipped. An entry, name or
   version the translator does not know is a translation error. A misspelled
   header can therefore never silently change what a program means.
4. **One form.** Every entry has the same shape, so a future entry is a new
   word, never new syntax.
5. **The header is ours.** It is not part of the 1972 language, so its form is
   chosen for clarity. It is written in the same alphabet as the program: the
   names in it are Russian, like the language's own words.
6. **Everything is optional.** Each entry has a default, so a header says
   only what matters about this program. A file with no header at all means
   what it meant before headers existed.

## Position and extent

The header is every token before the first `начало` token of the file. It
ends at that token, which also begins the program. Consequently:

- The word `начало` cannot appear in a header, except inside a string.
- Nothing after the first `начало` can alter the selection.
- A file whose first token is `начало` has an empty header.

## Lexical rules

The header is read under the same source encoding (UTF-8, LS §3.1) and
whitespace rules (LS §3.2) as the program, with one difference: spaces
inside names and numbers are not joined in the header (`docs/source-text.md`,
"Spaces inside names and numbers"), so a name in the header cannot contain
a space. Its tokens are:

| Token | Example | Rule |
|---|---|---|
| word | `нужно`, `Катунь`, `ФЭСМ` | A name of the language (LS §3.5) |
| number | `1972`, `2` | Unquoted decimal (LS §3.4) |
| hyphen | `-` | The keyboard hyphen, U+002D. Joins the parts of an id |
| string | `"сумма чисел"` | Double quotes. Stays on one line; cannot contain a double quote |
| punctuation | `;` `,` | |

Any other token in a header is an error. In particular:

- **Single quotes do not occur in a header.** In EPSILON they enclose code
  names (LS §3.5), and they keep that single meaning.
- **Strings are part of the header whether or not the program selects the
  `строки` extension.** That extension concerns the program text.

Words are compared whole, by exact code point, and **case matters**, as it
does for names in the language. The machine's significant-prefix rule
(LS §3.5) does not apply: the header is read before the machine is known.

Header words are **not reserved words.** `язык` or `нужно` after `начало` is
an ordinary name.

The English header words mean exactly the same; `machine ФЭСМ; needs строки;
begin` is a header. The names in it are not translated. Mixing the two
languages in one file draws `W_MIXED_KEYWORDS` (`docs/source-text.md`, "English
spellings"). The header ends at the first `начало` or `begin`.

## Ids

A language, a machine or a feature is identified by an **id**:

```
id       = part { "-" part }
part     = word | number
```

written without spaces: `Эпсилон-1972`, `Катунь-1`, `строки`, `ФЭСМ-4`.

- **A trailing number part is the version.** `Катунь-1` is version 1 of
  `Катунь`. Everything before it is the name.
- **A name never ends in a number part.** So the rule above has no
  exceptions, and an id can be read without knowing which names exist.
  (`БЭСМ6` is one word; its digit is not a part.)
- **Versions are whole numbers.**
- **A name has one spelling,** and it follows ordinary Russian orthography: a
  proper name is capitalised (`Катунь`, `Эпсилон`, `Минск22`), an
  abbreviation is in capitals (`ФЭСМ`, `БЭСМ6`), a common noun is in lower
  case (`строки`). Whoever names a feature thereby chooses its spelling.
- **A name that differs from a known one only by case is still unknown,** but
  the error says which name was probably meant. This holds for needed files
  too, and on every file system: `катунь` never matches `Катунь.eps`.
- **The version may be omitted.** `Катунь` selects the version the translator
  provides. A program that names versions means the same under every
  translator that accepts it; one that omits them may change meaning when the
  translator changes. `--print-config FILE` shows the versions chosen.

## Grammar

```
file    = header program
header  = { entry }
entry   = word item { "," item } ";"
item    = id | string
```

The first word of an entry names the entry. Every entry ends with `;`,
including the last one before `начало`.

An entry word written in the plural denotes the same entry as its singular,
as with `список` / `списки` in the language (LS §3.3). Each entry's
specification lists its accepted spellings.

## Entries

Entries are of two sorts: those that say what the program **is**, and the one
that says what it **needs**.

### What the program is

| Word | Plural | English | Items | Meaning |
|---|---|---|---|---|
| `язык` | | `language` | exactly one id | The language the source is written in. Today `Эпсилон-1972` |
| `машина` | | `machine` | exactly one id | The machine the program is written for (`docs/machines.md`) |
| `описание` | `описания` | `description`, `descriptions` | one or more strings | A description of the program for human readers. No effect on translation or execution |
| `библиотека` | | `library` | exactly one id, with its version | The name and version under which other files may need this one (see [Needing a file](#needing-a-file)). Optional |

### What the program needs

| Word | English | Items | Meaning |
|---|---|---|---|
| `нужно` | `needs` | one or more ids | The program depends on these features |

A feature is an extension (PE §1.3), a service or a library (PE §1.4). The
source does not say which: the kind is a fact about the feature, and is
reported by `--print-config`.

All three kinds share **one namespace** (PE §6): a name means one feature.
A feature may have a built-in part and a part written in EPSILON under that
one name (see [A feature in two parts](#a-feature-in-two-parts)).

### Rules common to all

- **Order.** Entries may come in any order, except that `язык`, if present,
  is the first entry. A future revision of this document may then change the
  rules for everything that follows it.
- **Repetition.** `язык`, `машина` and `библиотека` appear at most once. `описание` and
  `нужно` may repeat, and their items accumulate.
- **Duplicates.** Naming the same feature twice is an error, whether the two
  mentions carry the same version, different versions or none.
- **Kinds of item.** `описание` takes strings only; the other entries take
  ids only.

## Names in use

| Kind | Names |
|---|---|
| Language | `Эпсилон`, version `1972` |
| Machines | `ФЭСМ`, `М220`, `БЭСМ6`, `Минск22` |
| Features | `Катунь` (library, `docs/katun.md`), `строки` (extension: double-quoted strings in the program text), `ВводВывод` (extension with a library part: input and output, `docs/vvodvyvod.md`) |

Earlier drafts and earlier versions of the translator wrote these as
`portable-45@0.1`, `m220`, `katun@0.1` and so on.

## Resolution

The translator builds one *resolved configuration* (PE §6) from the header
and the command line, then checks it. Each of these is a translation error:

| Condition | PE reference |
|---|---|
| An unknown entry word, or an entry given items of the wrong kind or number | |
| An unknown language, machine or feature name | §3 |
| A known name at a version the translator does not provide | §3 |
| A library that needs a library which is unknown, or unavailable at the version asked for | §3 |
| A library written for a machine or language other than the program's | §3 |
| A `библиотека` entry without a version, or whose name is not the file's name | |
| A needed file that cannot be read, has no `начало` or does not end with `конец*` | |
| A cycle of needed files, or a chain of them more than 256 deep | |
| Two selected features that declare a conflict | §3 |
| A feature that does not support the selected machine | §3 |

Defaults, when neither the header nor the command line says otherwise:

| Entry | Default |
|---|---|
| `язык` | The language the translator implements, `Эпсилон-1972` |
| `машина` | `ФЭСМ`, at the version the translator provides; reported as the default (PE §6) |
| `описание` | None |
| `библиотека` | None: the file has no declared name or version |
| `нужно` | Nothing |

### A header governs its own file

A header determines how the text of **its own file** is read, and nothing
else does. A program may need other files, and each has its own header
(see [Needing a file](#needing-a-file)).

- **Extensions never travel.** An extension changes how text is read, so it
  applies only to the file whose header names it. A program that wants
  double-quoted strings writes `строки` in its own header, whatever its
  libraries use. A library whose source uses an extension names it in the
  library's header, and that changes nothing for the program.
- **Nothing is enabled implicitly in a file's text** (PE §3). Reading a file's
  header is enough to know which language it is written in.
- **Libraries a library needs are loaded for it.** They add procedures and
  storage; they do not change how any text is read. The program need not name
  them. They appear in the resolved configuration, marked with the library
  that asked for them. A clash between their names and the program's is the
  usual duplicate-name error.

So `нужно Катунь;` gives a program Katun's procedures, and
`нужно Катунь, строки;` also lets it write `ТЕКСТ("…")`.

An extension that changes behaviour at run time, not only how text is read,
would be harder to confine to one file. None exists yet; the rule stands, and
that case is to be worked out when it arises.

The resolved configuration is fixed before the program's first token is
parsed. Extensions may therefore change how the program text is read, but
never how the header is.

## Needing a file

**There is no separate kind of file called a library.** A library is simply a
file that another file needs. Any EPSILON source file can be needed, and any
can be translated on its own.

`нужно Катунь` looks for the file `Катунь.eps` or `Катунь.эпс` in the library
directories, and among the features built into the translator (extensions
and services). Every feature has a file; a built-in one has a row in the
translator as well (see [A feature in two parts](#a-feature-in-two-parts)).
The directories are searched in this order:

1. each `--library-path DIR` on the command line;
2. each directory in the environment variable `EPSILON_LIB`, separated by
   colons;
3. the translator's default directory, fixed when it is built. `make` sets
   it to the absolute path of `lib/` in the source tree; `epsilon` with no
   arguments prints it.

The first file found is the one used. Within one directory `Катунь.eps` is
tried before `Катунь.эпс`; a directory earlier in the order wins whatever the
extension. Empty entries in `EPSILON_LIB` are ignored, and so is a directory
that cannot be opened.

- **The match is exact.** A directory entry matches only if it is, byte for
  byte, `Катунь.eps` or `Катунь.эпс`, and only if it is a regular file (a symbolic link to one
  counts). This holds on a file system that ignores case. If nothing matches,
  the error lists the directories searched; if some directory holds a file
  whose name differs only by case, it adds "did you mean" with that name.
  If an entry of the exact name exists but is not a regular file (a
  directory, a FIFO) and no later directory has a regular one, the error
  names that entry instead: `'lib/Катунь.eps' is not a regular file`.
- **A file is identified by its device and inode,** not by its path. Two
  paths to one file, such as a symbolic link and its target, are one file:
  it is included once. A file with a `библиотека` entry must be needed
  through a path whose base name is that name, every time: if `Ссылка.eps`
  is a link to `Низ.eps`, which says `библиотека Низ-1`, then `нужно
  Ссылка` is `E_LIBRARY` whether or not `нужно Низ` came first. Needed
  through `Ссылка` first, the error is at the file's `библиотека` entry, as
  for any misnamed file; needed already as `Низ`, it is at the id `Ссылка`.
- **The path shown** in diagnostics and by `--print-config` is the directory
  as given, joined with the file name: `--library-path lib` gives
  `lib/Катунь.eps`.

### A feature in two parts

**Every feature has a file.** A library is nothing but its file. An extension
or a service is built into the translator, and it has a file too, in the
same directories and found in the same way. So the library directories list
everything a program can need, and each file's header says what it is.

Some features cannot be written in EPSILON alone, and cannot be built into
the translator alone either. Strings are the example: reading `"…"` in the
program text is the translator's work, while procedures over stored texts
would be ordinary EPSILON. Such a feature has two parts under one name:

| Part | Where it is | What it gives |
|---|---|---|
| Built in | A row of the translator's feature table | A change in how the text of the file that asked is understood |
| Written in EPSILON | The file `NAME.eps` or `NAME.эпс` in the library directories | Procedures, storage, statements that run first; or nothing but the header |

`нужно NAME` takes both. The file is loaded exactly as any needed file is,
and the built-in part applies to the file whose header has the entry, as
for any extension.

- **The file is required.** A built-in feature whose file is not found is
  `E_LIBRARY`, with the directories searched.
- **Its header describes it.** The file must have `библиотека NAME-N`, with
  the version of the built-in part, and an `описание` entry; otherwise
  `E_LIBRARY` in the file. Its body may be empty: `начало конец*`.
- **One version.** `нужно NAME-N` must agree with both parts.
- **The file's own text.** The built-in part applies to the file's own text
  without being named: a file that says `библиотека NAME-N` for a built-in
  `NAME` is read with it, whether it is needed or translated on its own.
  Writing `нужно NAME` there is a file needing itself, a cycle
  (`E_FEATURE_DEPENDENCY`).
- **Another file's need.** When a library needs `NAME`, the file is loaded
  for it like any library a library needs; the built-in part still applies
  to that library's text only.
- **Shown twice.** `--print-config` lists the feature on its `extensions:`
  or `services:` line and the file on `libraries:`.

`lib/строки.eps` is the file of `строки`. Its procedures on stored texts
(`docs/strings.md`, "Procedures") are written there.

### What happens to a needed file

Its statements are placed at the start of the program that needs it, before
the program's own first statement. So its procedure declarations become
available, and its other statements run first, as initialisation.

- Files needed by a needed file are placed before it. A file is included
  once, however many files need it. A cycle is an error, and so is needing
  the main file itself.
- The order is that of loading: each file's own needs first, then the file,
  then the next name. If the program needs А and Б and both need В, the
  order is В, А, Б, and В's statements run once.
- A chain of files needing files may be at most 256 deep.
- A needed file is included whole: the tokens between its `начало` and its
  final `конец*`, followed by a `;` (reported, if ever, at that `конец`). It
  must have a `начало` and must end with `конец*`.
- Nothing forbids `стоп` in a needed file, but the program would stop there.
  A file meant to be needed does not stop; translated and run on its own, it
  therefore ends without `стоп`, which is the ordinary failure for that
  (`R_FELL_OFF_END`).
- Every token keeps its file. A diagnostic, at translation or at run time,
  names the file and the line and column within it.

### The needed file's header

```
библиотека Катунь-1;
описание "Катунь: печать текста и чисел";
машина ФЭСМ-4;
начало
    …
конец*
```

The entry `библиотека` is **optional**. It does not make the file a different
kind of file; it declares the name and version under which the file is
offered.

- If present, it gives both parts: a name and a version. `библиотека Катунь;`
  without a version is an error.
- The name must be the file's name: `библиотека Катунь-1;` belongs in
  `Катунь.eps`. This is checked whenever the entry is present, also when the
  file is translated on its own.
- A file without the entry can still be needed, by its file name, but only
  without a version.

| Entry | Effect when the file is needed |
|---|---|
| `библиотека` | `нужно Катунь-1` requires the file to say `библиотека Катунь-1`. A file with no `библиотека` satisfies `нужно Катунь` only |
| `машина` | If stated, the needing program's machine must agree. If omitted, the file makes no claim |
| `язык` | If stated, must agree with the program's |
| `нужно` | Extensions for this file's own text; other files this file needs |
| `описание` | None |

`машина` and `язык` are compared by name and, where the needed file gives
one, by version: `машина ФЭСМ;` in a needed file agrees with a program on
`ФЭСМ-4`.

### Private names

The language has one global namespace (LS §2.3). It also reserves names
beginning with `ь` for the internals of library procedures (LS §3.5), and the
1972 system made such names local in practice: a tool replaced them with
unique names when a procedure entered the library.

Here that is one rule:

**A name beginning with `ь` or `Ь` is private to the file it is written in.**

- Every file may use such names, the main program included.
- `ьн` in one file and `ьн` in another are different names. The translator
  keeps them apart; diagnostics show the name as written.
- Every other name is global. A file's author writes what it offers to others
  as ordinary names and everything else with `ь`.
- An open procedure declared in one file and expanded in another still
  refers to the private names of the file it was written in.
- The scope is the file, not the procedure: two procedures in one file share
  their `ь` names, as in 1972.
- The rule covers every kind of name: scalars, words, vectors, labels, closed
  and open procedures, formals and code names. `'ьк'` in one file and `'ьк'`
  in another are two codes. An open procedure whose name begins with `ь` can
  be called only from its own file; from another, the call is to an
  undeclared procedure.
- The machine's significant-prefix rule applies within a file as usual. On
  `М220`, `ьсчётчик` and `ьсчётные` in one file are one name; in two files
  they are two.
- `--dump ьн` shows the main file's `ьн`. A needed file's private names
  cannot be dumped.

Under `--strict-1972`, a value, program or code name beginning with `ь` or
`Ь` remains the error LS §3.5 makes it, `E_RESERVED_NAME`; a code name is
rejected at its `код` declaration. A strict program has no header, so it
needs no file.

### Names shared between files

Every name that does not begin with `ь` is one name across all the files of
a program. Using another file's name as what it is is the point: a program
calls a library's procedure, reads and assigns its scalars.

Any other use is a clash: declaring the name again, of whatever kind; making
it a label; using another file's procedure or label as a value (except a
data label of a file loaded earlier, `docs/fesm.md`, "Data words"); naming as a
closed procedure's formal another file's label or procedure. A clash between two files is `E_DUP_NAME`, reported in
the file loaded later. The message cites the position in the other file, or
the call of the open procedure whose expansion put the name there; a clash
of two code names or of two open procedures of the same name cites none.
The main file is always loaded last, so a program that reuses a library's
name gets the error at its own line:

```
$ ./build/epsilon check --library-path lib clash.eps
clash.eps:3:11: error[E_DUP_NAME]: 'СВ' clashes with the scalar 'СВ' at lib/Катунь.eps:5:35
```

where `clash.eps` declares `слово СВ[3:6];` after `нужно Катунь;`. Between
two needed files, the one later in the loading order above gets the error.
Within one file, every check is as without needed files.

## Command line

| Option | Effect |
|---|---|
| `--machine ID` | Selects the machine. Replaces the former `--profile` option |
| `--need ID` | Adds a feature, of any kind, as if the program's header named it. Replaces the former `--extension` option |
| `--library-path DIR` | Adds a directory searched for needed files, before those of `EPSILON_LIB` and the default one. May be repeated. An empty DIR is a usage error |
| `--strict-1972` | Rejects any non-empty header, and cannot be combined with `--need` |
| `--print-config FILE` | Prints the resolved configuration for that file, after loading the files it needs |

Ids on the command line are written as in a header: `--need Катунь-1`. A
file named by `--need` is needed by the program, as if its header said so.

`--print-config` lists the needed files on its `libraries:` line, in loading
order, each with the version from its `библиотека` entry if it has one, the
path it was found at, and, for a file the program did not name itself, the
file that needed it first. For the program `dia.eps`, `нужно А, Б;`, where
`А.eps` has no `библиотека` entry and needs `В`, `В.eps` is
`библиотека В-3` and `Б.eps` is `библиотека Б-1`:

```
$ ./build/epsilon --print-config --library-path tests/lib/c dia.eps
language: Эпсилон-1972
machine: ФЭСМ-4 (default)
extensions: (none)
services: (none)
libraries: В-3 (tests/lib/c/В.eps; needed by А), А (tests/lib/c/А.eps), Б-1 (tests/lib/c/Б.eps)
backend: vm
```

The `extensions:` line is the main file's; the extensions a needed file
selects for its own text are not listed.

Options and header are merged:

- Features from both are combined. Naming a feature in both places is not an
  error if the two mentions agree.
- Two mentions agree if they carry the same version, or if at least one
  carries none; the explicit version, if any, is the one selected.
- A machine, or a feature version, given in both places with different
  explicit values is an error. The command line never overrides the source.
  To check a program against another machine, change or remove its `машина`
  entry.

## Diagnostics

Header errors are reported like any other, at the line and column of the
offending token; lines are counted from the top of the file, header included.
An error in a needed file's header is reported in that file. An error about
finding or accepting a needed file is reported at the id that names it.
Paths inside a message write each byte that is not valid UTF-8 as `\xHH`;
the `PATH:LINE:COL` prefix shows the path as given.

| Code | When |
|---|---|
| `E_HEADER_SYNTAX` | Malformed entry or id, unexpected token, missing `;`; a `библиотека` id without a version |
| `E_HEADER_UNKNOWN` | Unknown entry word, or items the entry does not accept |
| `E_HEADER_DUP` | `язык`, `машина` or `библиотека` repeated; a feature named twice |
| `E_HEADER_ORDER` | `язык` is not the first entry |
| `E_HEADER_IN_STRICT` | A header under `--strict-1972` |
| `E_FEATURE_UNKNOWN` | Unknown name: not built in, and no file of that name (the message lists the directories searched). Unknown version of a known name; a needed file whose `библиотека` entry has another version, or that has none when a version is asked for |
| `E_FEATURE_DEPENDENCY` | A file needed by a needed file cannot be found; a cycle of needed files, or needing the main file; a chain more than 256 deep |
| `E_FEATURE_CONFLICT` | Conflicting features, a machine a feature does not support, or header and command line disagree; a needed file written for another machine or language |
| `E_LIBRARY` | A `библиотека` entry whose name is not the file's; a needed file that cannot be read, or larger than the source limit |
| `E_SYNTAX` | A needed file with no `начало`, or not ending with `конец*` |
| `E_DUP_NAME` | A clash between files ([Names shared between files](#names-shared-between-files)) |

## Compatibility

- A translator that predates this document rejects any header at its first
  token. This includes the `epsilon` translator before headers are
  implemented, and any strict 1972 translator. No header can be "ignored" by
  them.
- A source that needs no feature should carry no header, so that it stays
  acceptable to a translator without header support.

## Examples

Valid:

```
машина ФЭСМ-4; нужно Катунь-1, строки;
начало стоп конец*
```

```
описание "сумма чисел от 1 до 10";
нужно Катунь;
начало стоп конец*
```

Each of these is an error:

```
нужно Катунь-1                        missing ";"                 E_HEADER_SYNTAX
нужна Катунь-1;                       unknown entry word          E_HEADER_UNKNOWN
нужно Котунь-1;                       unknown feature             E_FEATURE_UNKNOWN
нужно Катунь-9;                       unknown version             E_FEATURE_UNKNOWN
нужно катунь;                         wrong case; "did you mean 'Катунь'?"   E_FEATURE_UNKNOWN
нужно 'Катунь';                       single quotes               E_HEADER_SYNTAX
нужно Катунь - 1;                     spaces inside an id         E_HEADER_SYNTAX
машина М220; язык Эпсилон-1972;       язык is not first           E_HEADER_ORDER
нужно Катунь-1, Катунь;               named twice                 E_HEADER_DUP
описанее "решение задачи 1";          unknown entry word          E_HEADER_UNKNOWN
описание решение;                     not a string                E_HEADER_UNKNOWN
```

## Decisions

| Question | Decision |
|---|---|
| How ids are written | Bare names, parts joined by hyphens; no quotes |
| How versions are written | A trailing `-number`; names never end in a number part; whole numbers only |
| May the version be omitted? | Yes. A bare name selects the translator's version |
| Free text | Double-quoted strings, used only by `описание` |
| Single quotes | Not used in the header; reserved for code names |
| Language of names | Russian, as in the program text |
| Case in names | Exact. One spelling per name, by Russian orthography; no case-insensitive matching. A case slip gets a "did you mean" hint |
| The machine's name | `ФЭСМ`, replacing `portable-45` |
| Command line against header | Disagreement is an error; the command line never overrides the source |
| Latin spellings of entry words | No. Cyrillic only, one spelling per word (plus its plural) |
| All entries optional | Yes; each has a default, and a typical header is `описание` and `нужно` |
| A file's name and version | The entry `библиотека NAME-N;`, optional, in any file; both parts required; the name must match the file name |
| Libraries | No separate kind. A library is a file another file needs; any file can be needed |
| Names beginning `ь` | Private to their file, in every file |
| Scope of a header | Its own file. Extensions never travel between files; libraries needed by a library are loaded for it |
| Separate entries per kind of dependency | No. One entry, `нужно`, and one namespace for extensions, services and libraries |
| Records of the configuration | `--print-config` prints it, needed files included. The IR records the machine and the main file's built-in features (`docs/ir.md`) |
| A built-in feature and its file | Every built-in feature has a file `NAME.eps`, required, with `библиотека` and `описание`; `нужно` takes both parts, with one version. So every feature can be found and read in the library directories |
| A clash between files | `E_DUP_NAME` in the file loaded later, citing the other |
| How deep files may need files | 256 levels, like the other nesting limits |
