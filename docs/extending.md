# Extending EPSILON

**Status: describes the translator as it is.**

A program gets something beyond the 1972 language by naming it in its
header: `нужно Катунь, строки;`. This document says how to make such a
thing. There are two ways, and the choice between them is not a matter of
taste:

| | A library | A language extension |
|---|---|---|
| Example | `Катунь` | `строки`, `ВводВывод` |
| What it adds | Procedures, storage, statements that run before the program | A change in how program text is understood |
| Written in | EPSILON only | C, in the translator, **and** an EPSILON file |
| Parts | One: the file `NAME.eps` | Two: a row in the translator and the file `NAME.eps` |
| The translator knows its name | No | Yes |
| Applies to | The whole program: its names are global | Only the file whose header names it |

**Write a library whenever the language can express what you need.** An
extension is for what it cannot: a new kind of token, a construct that needs
to know what only the translator knows (the element width of a vector, the
text of a string). Everything else, including the procedures that belong to
an extension, is EPSILON in a file.

How `нужно` finds and loads things is specified in
[program-header.md](program-header.md), "Needing a file" and "A feature in
two parts". This document is the practical side.

## Every feature has a file

Whatever a program can need has a file `NAME.eps` or `NAME.эпс` in a library
directory, and the header of that file says what it is. So listing the
library directories lists everything available, and reading a header
describes it. The default directory of a build is `lib/`.

## A library

A library is an EPSILON source file that another file needs. There is no
separate kind of file: any source file can be needed.

### The file

`lib/Счётчик.eps`:

```
библиотека Счётчик-1;
описание "Счётчик: считает вызовы";
начало
    СЧЁТ:=0;

замкнутая процедура ОТМЕТИТЬ;
начало ьшаг:=1; СЧЁТ:=СЧЁТ+ьшаг конец
конец*
```

A program uses it so:

```
нужно Счётчик;
начало
    ОТМЕТИТЬ; ОТМЕТИТЬ; x:=СЧЁТ;
    стоп
конец*
```

### Rules

- **Name and version.** `библиотека NAME-N;` must name the file. It is what
  `нужно NAME-N` checks. Without it the file can be needed only without a
  version.
- **Description.** `описание "…";` says what the library is for. Give one.
- **Machine.** A library that uses machine commands names its machine:
  `машина ФЭСМ-4;`. A program for another machine then gets
  `E_FEATURE_CONFLICT`. A library of plain EPSILON names none and works on
  every machine.
- **Public and private names.** A name beginning `ь` is private to the file,
  whatever its kind, and cannot clash with anyone's. Every other name is one
  name across the whole program. Make public only what the program is meant
  to use, and begin everything else with `ь`.
- **Statements run first.** The body is placed at the start of the program
  that needs it. Its statements outside procedures run before the program's
  first statement, once: use them for initialisation.
- **No `стоп`.** A `стоп` in a library would end the program before it
  starts. Translated on its own, a library therefore passes `check` and
  fails `run` with `R_FELL_OFF_END`.
- **Its own needs.** A library may need other libraries; they are loaded
  for it and the program need not name them.
- **Status, not failure.** A library reports through a status scalar the
  program may test (`СВ` in Katun, `СВВ` in ВводВывод). It does not end the
  program.

### What goes with it

| | Where |
|---|---|
| The file | `lib/NAME.eps` |
| Its contract | A document under `docs/`, as [katun.md](katun.md): every procedure, the status values, the names it takes, what it does not do. Add it to `docs/README.md` |
| Its tests | A corpus group `tests/corpus/lib-NAME/`, one program per behaviour, with `source: docs/NAME.md` |

No C changes. Nothing in `src/` names a library.

## A language extension

An extension changes how text is read, so part of it must be in the
translator. It still has a file, for two reasons: the file makes it visible
and described like everything else, and the file is where the part of the
feature that *can* be written in EPSILON goes.

`строки` is the model. Its translator part makes `"…"` an operand whose
value is the address of a stored text. Its file, `lib/строки.eps`, holds the
procedures over stored texts, `КОПИЯ` and `СРАВНИТЬ СТРОКИ`.

`ВводВывод` is the second example:
its constructs `ВВОД` and `ВЫВОД` are in the translator, because they need
the element width of a vector, and its procedures are in
`lib/ВводВывод.eps` ([vvodvyvod.md](vvodvyvod.md)).

### Part one: the translator

1. **A row** in `feature_table` in `src/feature.c`: the name, the version
   and the kind (`FK_EXTENSION`, or `FK_SERVICE` for something provided at
   run time).
2. **The behaviour,** in the stage it belongs to, switched on whether the
   file being read has the feature. `Config.features` holds the main file's
   features and `Needed.features` each needed file's; `config_has` and
   `features_have` test them. For `строки` the test is in `src/translate.c`
   and the rest in the lexer, sema and lowering. `ВводВывод` has a stage of
   its own, `src/construct.c`, between open-procedure expansion and the
   parser: it rewrites tokens into EPSILON, and nothing after it knows the
   feature exists. Prefer that where it is enough.
3. **Per file, always.** A token's `loc.file` says which file it is from.
   The extension applies to a file only if that file's header names it, or
   the file is the extension's own.
4. **If it reaches the IR,** follow "An instruction or operand kind" in
   `AGENTS.md` and update [ir.md](ir.md). Prefer lowering to what the IR
   already has: `строки` needs no instruction of its own.
5. **Tests:** unit tests in the stage's `tests/test_*.c`, and a corpus
   group.

### Part two: the file

`lib/строки.eps`:

```
библиотека строки-1;
описание "строки: текст в двойных кавычках как операнд, значение которого - адрес хранимого текста";
описание "Это не обычная библиотека, а библиотечная часть расширения языка.";
описание "Само расширение встроено в транслятор: он знает имя строки и сам разбирает текст в кавычках.";
описание "Этот файл обязателен: без него транслятор не примет нужно строки.";
описание "Процедуры: КОПИЯ переносит ячейки, СРАВНИТЬ СТРОКИ сличает два хранимых текста.";
машина ФЭСМ;
начало
    {здесь процедуры КОПИЯ и СРАВНИТЬ СТРОКИ}
конец*
```

- **It is required.** Without it `нужно строки` is `E_LIBRARY`.
- **`библиотека NAME-N`** with the version of the row, and at least one
  **`описание`**; otherwise `E_LIBRARY` in the file.
- **Say what it is.** The description states that this is the library part
  of a language extension and that the translator knows the name. A reader
  of the directory must be able to tell it from a pure library.
- **The body** is empty, or holds the feature's procedures, written by the
  rules for a library above.
- **Machine.** A file that uses machine commands names its machine, as a
  library does, and the feature is then available on that machine only:
  `ВводВывод` is for `ФЭСМ-4`, whose commands it uses; `строки` is for
  `ФЭСМ` of any version.
- **A contract between the parts.** When the translator part writes calls
  to names of the file, as the constructs of `ВводВывод` do, the
  specification lists those names and what they must do.
- **Its own text has the extension** without naming it. Do not write
  `нужно NAME` in the file: that is a file needing itself, a cycle.

### What the program sees

One line, `нужно строки;`, gives both parts: the translator part for the
program's own text, and whatever the file declares, for the whole program.
`--print-config` shows the feature on `extensions:` and its file on
`libraries:`.

A library that needs an extension gets it for its own text only. The
program still names the extension itself if its own text uses it.

### What goes with it

| | Where |
|---|---|
| The row and the behaviour | `src/` |
| The file | `lib/NAME.eps` |
| Its specification | A document under `docs/`, as [strings.md](strings.md), covering both parts. Add it to `docs/README.md` |
| A difference from the 1972 language | A row in [upstream.md](upstream.md) |
| Its tests | `tests/test_*.c` and a corpus group: `tests/corpus/ext-strings/`, `tests/corpus/lib-vvodvyvod/` |

Under `--strict-1972` there is no header and so no `нужно`: nothing in this
document is available to a strict program.

## Checking your work

```sh
./build/epsilon check lib/NAME.eps           # the file translates on its own
./build/epsilon --print-config PROGRAM.eps   # what PROGRAM's header resolves to
make test && make lint
```

## Documents that must agree with this one

| Document | What this one relies on |
|---|---|
| [program-header.md](program-header.md), "Needing a file", "A feature in two parts", "Private names" | The rules themselves |
| `AGENTS.md`, "Adding things" | The short form of the same steps, for someone changing the translator |
| [katun.md](katun.md) | The example of a library |
| [strings.md](strings.md), [vvodvyvod.md](vvodvyvod.md) | The examples of an extension |
