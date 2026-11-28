# Documents

Every document of the project, with what it is for. Keep this list current:
update it in the same change that adds, renames, removes or changes the
status of a document.

**Status** says how the document relates to the translator today:
*implemented* (describes what the code does), *draft* (agreed design, not yet
built), *reference* (about the language or its history, independent of the
code), *record* (kept for history; not maintained).

## The language

| Document | What it is | Status |
|---|---|---|
| [upstream.md](upstream.md) | How this project reads the two upstream documents below: never edited, latest version only, overridden by our own documents. Lists every difference and what each new version changed | implemented |
| [EPSILON-Language-Specification-v0.4.md](EPSILON-Language-Specification-v0.4.md) | "LS". Upstream. The 1972 reference language, restated from the formal definition in the monograph [SYS72] with the manual and the authors' 1973 Trondheim paper: lexical rules, declarations, statements, procedures, what is left to each machine, the original grammar. The authority for the translator's behaviour | reference |
| [EPSILON-Profiles-and-Extensions-v0.4.md](EPSILON-Profiles-and-Extensions-v0.4.md) | "PE". Upstream. A proposed architecture around the language: profiles (our machines), extensions, services, libraries, the conformance corpus, a decision register | reference |
| [EPSILON-Katun-1972-Translation.md](EPSILON-Katun-1972-Translation.md) | The manual's section on the «Катунь» processor, pp. 53–56: English translation, Russian transcription, and what the text does and does not establish | reference |

## What a program can rely on

| Document | What it is | Status |
|---|---|---|
| [program-header.md](program-header.md) | The header before `начало`: `язык`, `машина`, `описание`, `библиотека`, `нужно`. Ids and versions, must-understand, needing a file, private `ь` names | implemented |
| [cells-words-characters.md](cells-words-characters.md) | What a cell, a machine word, a `слово`, an element, a character and a byte are here, and the two rules for input and output that follow | reference |
| [extending.md](extending.md) | How to add to EPSILON: a library written in EPSILON, and a language extension in two parts, a row in the translator and its required file. When to choose which, the rules for each, what goes with it | implemented |
| [machines.md](machines.md) | What a machine is (rules, command set, memory representation, execution policy), how backends relate to machines, the four-field command form, program representation, ФЭСМ-4 with its printer and reader commands, and the check-only historical machines with their rules | implemented |
| [source-text.md](source-text.md) | How source is read on every machine: UTF-8, letters, reserved words in Russian and English, ASCII aliases, spaces inside names and numbers with their warnings, numbers written with the prefixes `0b`, `0o`, `0d`, `0x` | implemented |
| [translator.md](translator.md) | The translator whatever the machine: the resolved configuration, its own rules and limits, diagnostics and exit codes, testing | implemented |
| [fesm.md](fesm.md) | The machine the translator implements, `ФЭСМ-4` (formerly `portable-45@0.1`): arithmetic, memory, every case the language leaves undefined with its failure code; machine commands, the printer and the reader; data words; what a ФЭСМ backend must provide | implemented |
| [strings.md](strings.md) | The `строки` extension: double-quoted strings, stored texts, where a string may stand; the procedures `КОПИЯ` and `СРАВНИТЬ СТРОКИ` | implemented |
| [katun.md](katun.md) | The Катунь output library: `ТЕКСТ`, `ЧИСЛО`, `СТРОКА`, the status scalar `СВ`, limits, and what is reconstructed against what is ours. Implemented by `lib/Катунь.eps` | implemented |
| [vvodvyvod.md](vvodvyvod.md) | ВводВывод, input and output in two layers, a feature in two parts. Text, in `lib/ВводВывод.eps`: `ВВОД СИМВОЛА`, `ВВОД СТРОКИ`, `ВВОД ПОЛЯ`, `ВВОД ЧИСЛА`, `ВЫВОД СИМВОЛА`, `ВЫВОД СТРОКИ`. Raw bytes, constructs of the translator: `ВВОД(v, n)` and `ВЫВОД(v, n)`, also `input` and `output`, each element as the bytes its declared width needs. Files: `ФАЙЛ`, `ЗАКРЫТЬ ФАЙЛ`, selecting the current channels, positions. The status scalar `СВВ` and the count `СЧВВ` | implemented |

## Historical programs

| Document | What it is | Status |
|---|---|---|
| [sys72.md](sys72.md) | Programs from the 1972 monograph: the examples of its formal chapters and the statement forms of its M-220 tables as corpus programs, the notation used for them, every change to the printed text | implemented |
| [esel.md](esel.md) | The ESEL compiler and interpreter from the authors' 1973 paper, running as `tests/corpus/pr74/esel-compiler.eps` and `esel-interpreter.eps`: how to run them, ESEL's operators and coding, every change to the printed listings, defects left as printed | implemented |

## Inside the translator

| Document | What it is | Status |
|---|---|---|
| [ir.md](ir.md) | The intermediate representation: operands, instructions, how source lowers (machine commands to `cmd`, strings to the addresses of stored texts), closed procedures, the listing printed by `epsilon ir` | implemented |
| [superpowers/specs/2026-11-11-header-machine-katun-design.md](superpowers/specs/2026-11-11-header-machine-katun-design.md) | Implementation design for the header, ФЭСМ-2, strings and Katun, in four steps, implementing program-header.md, machines.md, strings.md and katun.md. All four steps are built | record |
| [superpowers/plans/2026-11-11-program-header.md](superpowers/plans/2026-11-11-program-header.md) | Implementation plan for step 1 of that design: the header, feature selection and the Russian machine names, in seven tasks. Carried out | record |
| [superpowers/plans/2026-11-11-fesm-2-printer.md](superpowers/plans/2026-11-11-fesm-2-printer.md) | Plan for step 2: machine command sets, ФЭСМ-2, the `cmd` instruction and the printer in the VM, in five tasks. Carried out | record |
| [superpowers/plans/2026-11-11-strings-extension.md](superpowers/plans/2026-11-11-strings-extension.md) | Plan for step 3: the `строки` extension and stored texts in the IR, in three tasks. Carried out | record |
| [superpowers/plans/2026-11-11-needed-files-katun.md](superpowers/plans/2026-11-11-needed-files-katun.md) | Plan for step 4: finding and splicing needed files, per-file rules, private `ь` names, name clashes, and `lib/Катунь.eps`, in eight tasks. Carried out | record |
| [superpowers/plans/2026-11-11-epsilon-translator-core.md](superpowers/plans/2026-11-11-epsilon-translator-core.md) | The plan from which the present translator was built. Its file paths predate later moves | record |
| [superpowers/specs/2026-11-21-spaces-in-names-and-numbers-design.md](superpowers/specs/2026-11-21-spaces-in-names-and-numbers-design.md) and [its plan](superpowers/plans/2026-11-21-spaces-in-names-and-numbers.md) | Design and plan for spaces inside names and numbers, ALGOL-60 style. Carried out | record |
| [superpowers/specs/2026-11-21-english-keywords-design.md](superpowers/specs/2026-11-21-english-keywords-design.md) and [its plan](superpowers/plans/2026-11-21-english-keywords.md) | Design and plan for English keywords and header words. Carried out | record |
| [superpowers/specs/2026-11-21-data-words-design.md](superpowers/specs/2026-11-21-data-words-design.md) and [its plan](superpowers/plans/2026-11-21-data-words.md) | Design and plan for data words on ФЭСМ and program representation as a property of a machine. Carried out | record |
| [superpowers/specs/2026-11-21-input-design.md](superpowers/specs/2026-11-21-input-design.md) and [its plan](superpowers/plans/2026-11-21-input.md) | Design and plan for the reader command of ФЭСМ-4 and the library ВводВывод. Carried out | record |

## Libraries

Libraries are EPSILON source, not documents; each has its contract above.

| File | What it is |
|---|---|
| [../lib/Катунь.eps](../lib/Катунь.eps) | `Катунь-1`, the output library of [katun.md](katun.md). `lib/` is the translator's default library directory |
| [../lib/строки.eps](../lib/строки.eps) | The file of the built-in extension `строки-1` of [strings.md](strings.md), with its procedures `КОПИЯ` and `СРАВНИТЬ СТРОКИ` |
| [../lib/ВводВывод.eps](../lib/ВводВывод.eps) | `ВводВывод-1`, the library part of the input and output feature of [vvodvyvod.md](vvodvyvod.md) |

## Elsewhere

| File | What it is |
|---|---|
| [../README.md](../README.md) | What the translator is, how to build it, command-line usage |
| [../AGENTS.md](../AGENTS.md) | The state of the project and its conventions, for anyone (or any agent) about to change the code |
