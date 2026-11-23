# Upstream documents

Two documents come from outside this project. They are written from the
historical sources by someone who does not see this translator, and new
versions may arrive at any time.

| Short name | File | Version | What it is |
|---|---|---|---|
| **LS** | [EPSILON-Language-Specification-v0.3.md](EPSILON-Language-Specification-v0.3.md) | 0.3, 2026-11-21 | The reference language, reconstructed from the 1972 manual [KR72], the 1970 Tbilisi proceedings [TB70] and Pottosin and Rar's Trondheim paper [PR74] |
| **PE** | [EPSILON-Profiles-and-Extensions-v0.2.md](EPSILON-Profiles-and-Extensions-v0.2.md) | 0.2, 2026-11-21 | A proposed architecture around the language: profiles, extensions, services, libraries, a conformance corpus |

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
| `portable-45@0.1`, `m220`, `besm6`, `minsk22` (PE §2, §6) | `ФЭСМ-3`, `М220-1`, `БЭСМ6-1`, `Минск22-1`: bare Russian names with a whole-number version after a hyphen | [program-header.md](program-header.md), [fesm.md](fesm.md) |
| The open rows of `portable-45` marked TBD (PE §2) | All decided for `ФЭСМ-3` | [fesm.md](fesm.md) |
| A profile exposes raw machine commands as opaque text, or rejects them (PE §2) | A machine has a command set: none, opaque or defined. `ФЭСМ-3` defines two commands, the printer and the reader | [machines.md](machines.md), [fesm.md](fesm.md) |
| Features are selected by an out-of-band manifest or compiler flags; the source gains no directive (PE §6) | The **program header** before `начало`, with `язык`, `машина`, `описание`, `библиотека`, `нужно`. Flags may add to it and never override it. There is no manifest | [program-header.md](program-header.md) |
| Services and libraries have namespaces separate from extensions (PE §6) | One namespace for every feature. The kind is a property of the feature and is shown in the resolved configuration | [program-header.md](program-header.md) |
| Library packages such as `epsilon-hash-fixed@0.1` (PE §6) | A library is an EPSILON source file that another file needs, found by name in the library directories. No package format | [program-header.md](program-header.md) |
| Nothing about the scope of an extension across files (PE §3) | A header governs its own file. An extension never travels between a library and the program | [program-header.md](program-header.md) |
| Names beginning `ь` are reserved; user source must not create them (LS §3.5) | Private to the file they are written in. `--strict-1972` keeps the LS rule | [program-header.md](program-header.md) |
| Катунь is a historical preprocessing and output-formatting system, to be kept apart from modern I/O (PE §5.5) | `Катунь-1` is our reconstruction of its output procedures as a library in EPSILON. It prints and does nothing else | [katun.md](katun.md) |
| Spacing inside unquoted names is implementation-defined (LS §3.2) | Insignificant, as in ALGOL 60 and as the authors' own `vel tag` / `v el tag` implies: `id list` is `idlist`, `50 000` is 50000. Not in the header | [fesm.md](fesm.md) |
| Free text may follow a closed procedure header (LS §3.6) | Also an open procedure header, as in the authors' 1973 compiler (PR74 p. 427) | [fesm.md](fesm.md) |
| LS Appendix E lists English source spellings as information and requires no translator to accept both forms | Both are accepted, with no mode, and English header words are added. `proc` is not accepted | [fesm.md](fesm.md) |
| Program-resident data: when labelled program storage is readable as data, with writability undecided (PE §2) | On `ФЭСМ` a label used as data makes its parenthesised words data words: in memory, writable, never executed. Where the program lives is a property of a machine | [fesm.md](fesm.md), [machines.md](machines.md) |
| `input` and `output` are historical standard procedures with two calling forms; medium, coding, end of input and errors are not established (LS §8, PE §5.1) | The library `ВводВывод-1`, in EPSILON: two arguments only (address, length in cells), a cell as a line of 15 octal digits, status in `СВВ`. Under it, the reader command of `ФЭСМ-3` | [vvodvyvod.md](vvodvyvod.md), [machines.md](machines.md) |
| No string literals (LS §3) | The extension `строки` | [strings.md](strings.md) |
| Corpus groups (PE §7) | The same layout under our names: `machine-fesm` and `machine-m220` for PE's `profile-…` groups, and our own groups `header`, `ext-strings`, `lib-katun`, `kr72` (examples from the 1972 manual) | `tests/corpus/` |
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
