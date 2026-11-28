# Upstream documents

Two documents come from outside this project. They are written from the
historical sources by someone who does not see this translator, and new
versions may arrive at any time.

| Short name | File | Version | What it is |
|---|---|---|---|
| **LS** | [EPSILON-Language-Specification-v0.4.md](EPSILON-Language-Specification-v0.4.md) | 0.4, 2026-11-27 | The reference language, restated from the formal definition in the 1972 monograph [SYS72], with the manual [KR72], the 1970 Tbilisi proceedings [TB70] and Pottosin and Rar's Trondheim paper [PR74] |
| **PE** | [EPSILON-Profiles-and-Extensions-v0.4.md](EPSILON-Profiles-and-Extensions-v0.4.md) | 0.4, 2026-11-27 | A proposed architecture around the language: profiles, extensions, services, libraries, a conformance corpus |

Every other document says "LS" and "PE" and means these files.

## Rules

- **They are never edited here.** A decision of this project goes into one of
  our own documents, never into LS or PE.
- **Only the latest version of each is kept.** Earlier versions are in the
  git history.
- **Our documents win.** Where one of our documents says something else than
  LS or PE, ours describes the translator. The known differences are listed
  below; LS and PE will not mention them, in this version or a later one.
- **LS binds, PE advises.** LS is the authority for the language's behaviour.
  PE is a proposal: this project follows its layering and departs from its
  mechanisms where the table says so.

## Where this project differs

| LS or PE says | This project | Where |
|---|---|---|
| "Execution profile" (PE §1.2) | **Machine**. The same thing under the name the 1972 manual's readers would use. | [machines.md](machines.md) |
| `portable-45@0.1`, `m220`, `besm6`, `minsk22` (PE §2, §6) | `ФЭСМ-4`, `М220-1`, `БЭСМ6-1`, `Минск22-1`: bare Russian names with a whole-number version after a hyphen | [program-header.md](program-header.md), [fesm.md](fesm.md) |
| The open rows of `portable-45` marked TBD (PE §2) | All decided for `ФЭСМ-4` | [fesm.md](fesm.md) |
| A profile exposes raw machine commands as opaque text, or rejects them (PE §2) | A machine has a command set: none, opaque or defined. `ФЭСМ-4` defines two commands, the printer and the reader | [machines.md](machines.md), [fesm.md](fesm.md) |
| Features are selected by an out-of-band manifest or compiler flags; the source gains no directive (PE §6) | The **program header** before `начало`, with `язык`, `машина`, `описание`, `библиотека`, `нужно`. Flags may add to it and never override it. There is no manifest | [program-header.md](program-header.md) |
| Services and libraries have namespaces separate from extensions (PE §6) | One namespace for every feature. The kind is a property of the feature and is shown in the resolved configuration. Every built-in feature also has a file under its name, required, and `нужно` takes both | [program-header.md](program-header.md) |
| Library packages such as `epsilon-hash-fixed@0.1` (PE §6) | A library is an EPSILON source file that another file needs, found by name in the library directories. No package format | [program-header.md](program-header.md) |
| Nothing about the scope of an extension across files (PE §3) | A header governs its own file. An extension never travels between a library and the program | [program-header.md](program-header.md) |
| Names beginning `ь` are reserved; user source must not create them (LS §3.5) | Private to the file they are written in. `--strict-1972` keeps the LS rule | [program-header.md](program-header.md) |
| Катунь is a historical preprocessing and output-formatting system, to be kept apart from modern I/O (PE §5.5) | `Катунь-1` is our reconstruction of its output procedures as a library in EPSILON. It prints and does nothing else | [katun.md](katun.md) |
| Spacing inside unquoted names is implementation-defined (LS §3.2) | Insignificant, as in ALGOL 60 and as the authors' own `vel tag` / `v el tag` implies: `id list` is `idlist`, `50 000` is 50000. Not in the header | [source-text.md](source-text.md) |
| An unquoted numeral is decimal; a program name may begin with a digit (LS §3.4, §3.5) | A number may also be written `0b…`, `0o…`, `0d…`, `0x…`, also on the right of `константа` and `код`, where digits without a prefix stay binary. A name that begins so is always a number, never a label or a procedure. `--strict-1972` keeps the LS reading | [source-text.md](source-text.md) |
| LS Appendix E lists English source spellings as information and requires no translator to accept both forms | Both are accepted, with no mode, and English header words are added. `proc` is not accepted | [source-text.md](source-text.md) |
| Program-resident data: when labelled program storage is readable as data, with writability undecided (PE §2) | On `ФЭСМ` a label used as data makes its parenthesised words data words: in memory, writable, never executed. Where the program lives is a property of a machine | [fesm.md](fesm.md), [machines.md](machines.md) |
| `input` and `output` are historical standard procedures with two calling forms; medium, coding, end of input and errors are not established (LS §8, PE §5.1) | Constructs of the translator, the raw byte layer of the feature `ВводВывод-1`: two arguments (a vector or an address, and how many), each element as the bytes its declared width needs. `ВВОД` and `ВЫВОД` are their Russian names. A text layer of characters and lines stands beside them | [vvodvyvod.md](vvodvyvod.md) |
| A subscript or a vector length is a number, a constant or a scalar (LS §6.5) | Also a whole word, as the authors' 1973 programs write (`con list [t2]`), and a data label | [translator.md](translator.md) |
| A closed formal may be any simple variable, a label included (LS §7.8) | A label cannot be a formal: on `ФЭСМ` a label is not a cell unless it stands on a data word. Kept so until a program needs it | [translator.md](translator.md) |
| A closed library procedure is inserted because the program calls a name it does not declare, just before the first such call; the program's own declaration of the name wins (LS §7.9–7.10, [SYS72] §1.7.3.1 в–г) | A file is needed by name in the header and spliced whole after `начало`; a name declared in both is a clash | [program-header.md](program-header.md) |
| A formal of an outer open procedure inside a nested declaration is just a name there ([SYS72] §1.7.3.1 а) | Rejected, `E_OPEN_FORMAL_IN_INNER`: it reads as if the actual would arrive | [translator.md](translator.md) |
| A shift count has a machine-defined limit `R`; an assignment that loses a set bit, a subscript outside the vector, an unassigned scalar are undefined or machine-dependent (LS §§6.3, 7.4, 9.3) | `ФЭСМ` fails with a named code in each case; `R` is the word size | [fesm.md](fesm.md) |
| `portable-45` should not inherit the M-220's 36-bit arithmetic; its range is open (PE §2) | `ФЭСМ-4` keeps 36-bit arithmetic in 45-bit words, deliberately: it is the range the historical programs were written for, and nothing we have needs more. Signed and wider numbers are separate planned features | [fesm.md](fesm.md) |
| Minsk-22 words are 37 bits with the sign (LS §2.1) | `Минск22-1` has 36, the bits a program can use | [machines.md](machines.md) |
| Keywords are basic symbols of the alphabet, distinct from any sequence of letters (LS §3.3, [SYS72] §1.1.1). The EPSILON-M translator recognises a declarator by an underline mark before its letters and a space after ([SYS72] pp. 81–83), so the authors' programs freely use `код`, `слово`, `процедура`, `начало`, `конец`, `const`, `goto` as names | Keywords are reserved spellings, in lower case. An extract renames such a name. The six `Замкнутая` among 24 `замкнутая` in the EPSILON-M translator listing ([SYS72] pp. 61–88) are taken as misprints | [source-text.md](source-text.md), [esel.md](esel.md) |
| There is no comment syntax; a translator must not accept one without a named extension, and the `{…}` of printed listings is not source syntax (LS §3.6) | `{ … }` is a comment in every program, with no extension to select: the notation the authors used for notes on their listings in [PR74]. `--strict-1972` rejects it | [source-text.md](source-text.md) |
| Subtraction is written `−`, U+2212, in LS's examples, with the encoding left to the implementation (LS §§0, 3.3) | Only the ASCII `-`. U+2212 is not accepted, even as an alias: it looks like the hyphen | [source-text.md](source-text.md) |
| No string literals (LS §3) | The extension `строки` | [strings.md](strings.md) |
| Corpus groups (PE §7) | The same layout under our names: `machine-fesm` and `machine-m220` for PE's `profile-…` groups, and our own groups `header`, `ext-strings`, `lib-katun`, `kr72` (examples from the 1972 manual) | `tests/corpus/` |
| On the M-220 a closed formal must be a scalar not used before (LS §§2.3, 7.8, 9.3) | Not applied: the M-220 translator's own text reuses a formal ([SYS72] pp. 70–71). `M_FORMAL` is gone | [machines.md](machines.md) |
| A vector of words is a facility each machine supports or rejects (LS §4.5); the M-220 restricts subscripts to one name or number | Every machine accepts vectors of words and subscript sums. The historical limits were what a translator had not implemented yet, not properties of the machine | [machines.md](machines.md), [fesm.md](fesm.md) |
| LS body text says "list", "list header", "list of words" for `список` and "field" for `слог` | **Vector**, **vector head**, **vector of words**, **syllable**, as LS Appendix D gives them, after the authors' own English in [PR74]. The positions of a machine command stay *fields* | everywhere |

Historical `input` and `output` (LS §8, PE §5.1) are provided by the library
`ВводВывод-1` in their two-argument form only; see the table.

## When a new version arrives

1. Replace the file; remove the old version in the same change.
2. Compare it with the previous version, paragraph by paragraph.
3. For each change of substance decide: no effect, a change to one of our
   documents, or a change to the code. Record the result in the table above
   if it is a difference that will stay.
4. Update the version in the first table, and the file names in
   [README.md](README.md), `AGENTS.md` and the top-level `README.md`. No
   other document names the files.
5. Check every `LS §` and `PE §` citation whose section was renumbered.

### 2026-11-27: LS 0.3 → 0.4, PE 0.2 → 0.4

The versions rest on the formal definition of the language in the 1972
monograph [SYS72], chapter 1. LS gained the original grammar (Appendix F) and
the debugger's command language (Appendix G, outside this project). Section
numbers did not change. PE has no version 0.3.

Changed in the translator to follow LS:

- **A shift count is any operand** (LS §6.3): `a←k`. It was a number only.
  The count is checked at run time, `R_SHIFT_COUNT`; the IR instructions
  `shl` and `shr` take it as an operand.
- **Every code has a value** (LS §4.3): the pattern with `*` as 0, or the
  lower end of a range. A pattern or range code was `E_KIND` as an operand.
- **`↑` applies to a number, a constant and a code** (LS §6.4). Each such
  value gets a cell after the data words, shared by equal values as in the
  M-220 translator, and taking the address draws `W_CONSTANT_ADDRESS`.
- **Actuals are assigned in turn** (LS §7.8). They were all read first, so
  `П(q, p)` swapped; now both formals end with the old `q`. The IR lost its
  call temporaries.
- **No empty parentheses** (LS App. A): `П()` is `E_SYNTAX`, for closed and
  open procedures.
- **A nested open declaration is an ordinary one** (LS §7.9, [SYS72]
  §1.7.3.1 а). It was declared each time the outer procedure was expanded.
  Declarations nest at most 256 deep.

Already so, now confirmed: free text after an open procedure header (LS
§3.6), which is no longer a difference; vectors of words and subscript sums
on every machine (LS §2.1 calls the historical omissions no limit on a modern
implementation).

Noted, nothing changed: the formal list of separators includes the space
(LS §3.2), and LS still leaves spacing to the implementation; library result
scalars conventionally began with `Ъ` (LS §3.5), ours are `СВ` and `СВВ`;
the expected library services are listed without names ([SYS72] §2.10, LS
§8), and `ВводВывод` and `Катунь` fall under them.

Considered and kept as they were, see the table: a label as a formal of a
closed procedure, and the arithmetic range of `ФЭСМ`.

### 2026-11-21: LS 0.1 → 0.3, PE 0.1 → 0.2

The versions add [PR74] as a source. No behaviour of the translator changed.

- **Vector of words** (`список слов`) is now an optional facility of the core
  language that each machine supports or rejects (LS §4.5), not a Minsk-22
  peculiarity. The machines already behaved so: `ФЭСМ` and `Минск22` accept
  it, `М220` and `БЭСМ6` rejected it. Since then every machine accepts it;
  see the table above.
- **Vocabulary.** LS Appendix D gives the authors' English for the Russian
  terms. Our documents, messages and identifiers now follow it: *vector*,
  *vector head* and *vector of words* for `список`, *syllable* for `слог`,
  *declaration* for `описание` (also the usual word in other languages).
  Visible changes: `epsilon tokens` prints `VECTOR`; the IR listing writes a
  syllable as `.s[n]`; the error codes `P_WORD_LIST`,
  `E_FIELD_INDEX`, `R_FIELD_INDEX` and `R_FIELD_OVERFLOW` became
  `M_WORD_VECTOR`, `E_SYLLABLE_INDEX`, `R_SYLLABLE_INDEX` and
  `R_WIDTH_OVERFLOW` (the last also fires for a vector element).
  `M_WORD_VECTOR` and `M_INDEX_FORM` were removed later with their rules.
- **Profile → machine in the code too.** `src/profile.[ch]` is
  `src/machine.[ch]`, the type is `Machine`, the codes `P_…` are `M_…`
  (`P_MACHINE_COMMAND` is `M_COMMAND`) and their class prints as `machine
  error`. The corpus groups `profile-portable-45` and `profile-m220` are
  `machine-fesm` and `machine-m220`.
  Two terms are deliberately not taken. The authors say *compiler* for
  `транслятор`; we keep **translator**, since a compiler is today one kind of
  translator. They say *canonical language* for `эталонный язык`; LS and we
  say **reference language**, and the two mean the same.
- **Memory** (LS §2.6, PE §2): one word-addressed space, vector heads that
  can be read and assigned, visible aliasing. `ФЭСМ-2` already works so;
  labels were not data on it then; since, a label may stand on data words
  (see the table above).
- **`input` and `output`** are recorded as historical standard procedures
  with two calling forms and no Russian names (LS §8, PE §5.1). This is
  evidence, not a design: our planned `aoc-io` stands, and PE itself leaves
  room for modern I/O libraries beside the historical procedures.
- **Allocation** (PE §5.2). Executing a vector declaration allocates, and a
  program can read and assign vector heads, so an allocator can be ordinary
  EPSILON code. A runtime service for it is optional, to be added only where
  the machine cannot otherwise do what is needed, such as reclaiming memory.
- **English keywords** (`begin`, `vector`, `goto`…) are attested in [PR74]
  and recorded in LS Appendix E as information. (Accepted since; see the
  table above.)
- **PE lost its roadmap** (old §8); the decision register is now §8. The
  state and order of work of this project are in `AGENTS.md`.
- PE 0.1 as kept here had been edited by this project. Those edits were
  already stated in our own documents and are now only there.
