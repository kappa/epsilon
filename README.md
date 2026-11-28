# epsilon

A translator for EPSILON as reconstructed from its 1972 reference manual (see
the language specification below). It checks reference-language source and
runs it on ФЭСМ, a deterministic 45-bit virtual machine.
Pure C11, no dependencies.

## Build

```sh
make            # builds build/epsilon with cc
make test       # sanitized unit tests (needs clang), the conformance corpus and the CLI tests
```

## Try it

Save this as `sum.eps` (UTF-8):

```epsilon
нужно Катунь, строки;
начало
    i:=0;
    s:=0;
М1: i:=i+1;
    s:=s+i;
    i<10? да М1;
    ТЕКСТ("сумма = "); ЧИСЛО(0, 0, s); СТРОКА;
    стоп
конец*
```

```sh
$ ./build/epsilon run sum.eps
сумма = 55
```

The first line is the [header](#header): it asks for the output library
Катунь ([docs/katun.md](docs/katun.md)), which provides `ТЕКСТ`, `ЧИСЛО`
and `СТРОКА`, and for strings in double quotes. `--dump` shows storage after
`стоп`, after everything printed:

```sh
$ ./build/epsilon run --dump s sum.eps
сумма = 55
s=55
```

Errors carry a stable code and a location:

```sh
$ printf 'начало x:=-1; стоп конец*' > neg.eps
$ ./build/epsilon check neg.eps
neg.eps:1:11: error[E_SYNTAX]: expected a number, code name or value name, found '-'
```

Exit codes: 0 `стоп` reached or check passed, 1 translation error, 2 runtime
failure (or a write error on standard output), 64 usage error. A failed
write to standard output gives 2 even if the program saw it in the printer's
result, handled it and reached `стоп`.

## Printing

EPSILON has no `print` statement. A program prints with the machine command
`(1, x, 1, r)` of ФЭСМ-4, which sends the character whose code point is `x`
to standard output and sets `r` to 0, or to 1 once output has failed
([docs/fesm.md](docs/fesm.md#machine-commands)). Save this as `digits.eps`:

```epsilon
начало
    c:=48;
Ц:  (1, c, 1, r);
    c:=c+1;
    c≤57? да Ц;
    (1, 10, 1, r);
    стоп
конец*
```

```sh
$ ./build/epsilon run digits.eps
0123456789
```

Output is sent a line at a time, on each line break (code point 10), before
the program reads input, and at the end of the run; it may also be sent earlier, when the output buffer fills. A value that is not a Unicode scalar value is
`R_BAD_CHARACTER`.

## Reading

The machine command `(2, 0, 0, r)` puts the next character of standard input
into `r`: its code point, or 1114112 at the end of input
([docs/fesm.md](docs/fesm.md#machine-commands)). The library ВводВывод
([docs/vvodvyvod.md](docs/vvodvyvod.md)) provides input and output
in two layers. Text: `ВВОД СИМВОЛА` and `ВЫВОД СИМВОЛА` for one character,
`ВВОД СТРОКИ` and `ВЫВОД СТРОКИ` for one line, `ВВОД ПОЛЯ` for one field of
a line, `ВВОД ЧИСЛА` for a decimal number. Raw bytes: `ВВОД(v, n)` and
`ВЫВОД(v, n)` for `n` elements of a vector, each as the bytes its declared
width needs; these are also the `input` and `output` of the authors' 1973
programs. Files are opened with `ФАЙЛ` and selected with `КАНАЛ ВВОДА`
and `КАНАЛ ВЫВОДА`; everything else then works on them unchanged.

## Usage

```
epsilon check  [options] FILE     translate and run every static check, without executing; print nothing on success
epsilon run    [options] FILE     translate, execute on the selected backend
epsilon ir     [--lines] [options] FILE     print the IR, with comments: where each file's code begins, the name of a called procedure, the name of a variable at its first use; with --lines, "; PATH:LINE" before the instructions of each source line
epsilon tokens [--expanded] [options] FILE    one token per line: LINE:COL KIND text (PATH:LINE:COL for a needed file's token)
epsilon --print-config [options] [FILE]    print the configuration, with FILE's header if given

--machine ID        default ФЭСМ; also М220, БЭСМ6, Минск22
--need ID           as if the header said нужно ID: строки, or a file ID.eps or ID.эпс
--library-path DIR  look for needed files in DIR, before $EPSILON_LIB and the default directory; may be repeated; not empty
--strict-1972       reject ASCII aliases and any header
--backend NAME      default: the machine's; vm for ФЭСМ
--dump A,B,…        (run) after стоп print NAME=decimal per line, in the given order; undefined cell prints NAME=<undefined>
--memory WORDS      --max-steps N      --undecodable replace|stop
```

Keywords may be written in English, as in the authors' 1973 programs:
`begin i:=0; … i<10? yes M1; stop end*`. Options may come before or after FILE. Operators are written in Unicode (`×` `∨` `↑` `∈` …); ASCII aliases such as `*` and `!=` are accepted unless
`--strict-1972` is given. Subtraction is the ASCII `-` only. Spaces inside a name or a number mean nothing, as
in ALGOL 60: `S лев` is the name `Sлев` and `50 000` is 50000. A comment is
written in braces, `{ … }`. The machines `М220`, `БЭСМ6` and `Минск22` check
historical restrictions but do not execute:

```sh
$ ./build/epsilon run --machine М220 digits.eps
digits.eps:1:1: machine error[M_NO_BACKEND]: machine 'М220-1' is check-only; it has no backend to run the program
```

## Header

A program may begin with a header before `начало`, saying what it is about
and which machine it is written for ([docs/program-header.md](docs/program-header.md)).
Add one to `digits.eps`:

```epsilon
описание "цифры от 0 до 9";
машина ФЭСМ;
начало
    c:=48;
Ц:  (1, c, 1, r);
    c:=c+1;
    c≤57? да Ц;
    (1, 10, 1, r);
    стоп
конец*
```

The entries are `язык` (only `Эпсилон-1972`; first if present), `машина`,
`описание` or `описания` (one or more strings), `библиотека` (see
[Writing a library](#writing-a-library)) and `нужно`. Every entry is
optional. An id is a bare name with an optional version, `М220` or `М220-1`;
ФЭСМ exists at version 2, the other machines at version 1. The header words are not reserved after
`начало`. `--print-config` shows what a header resolves to:

```sh
$ ./build/epsilon --print-config digits.eps
language: Эпсилон-1972
machine: ФЭСМ-4
extensions: (none)
services: (none)
libraries: (none)
backend: vm
```

The header and the command line must agree:

```sh
$ ./build/epsilon check --machine М220 digits.eps
digits.eps:2:8: error[E_FEATURE_CONFLICT]: the header selects machine 'ФЭСМ', the command line 'М220'
```

`нужно` selects features: the extension `строки`, or a needed file such as
Катунь ([Libraries](#libraries)). `строки`
([docs/strings.md](docs/strings.md)) lets the program text contain
double-quoted strings. A string's value is the address of its stored text:
one cell holding the length, then one cell per character holding its code
point. Save this as `hello.eps`:

```epsilon
нужно строки;
начало
    список S[0×45];
    S:="привет";
    n:=S[1];
    i:=1;
Ц:  i:=i+1;
    (1, S[i], 1, r);
    i≤n? да Ц;
    (1, 10, 1, r);
    стоп
конец*
```

```sh
$ ./build/epsilon run hello.eps
привет
```

Assigning the string to the vector head `S` makes `S[1]` the length and
`S[2]`… the characters. Without `нужно строки` (or `--need строки`) a
double quote after `начало` is an error:

```sh
$ sed 1d hello.eps > nohdr.eps
$ ./build/epsilon check nohdr.eps
nohdr.eps:3:8: error[E_BAD_CHAR]: the character '"' is not an EPSILON symbol
```

The extension applies only to the file whose header names it: Катунь does
not select it, and `sum.eps` above does.

## Libraries

Any other name after `нужно` is a file: `нужно Катунь;` looks for
`Катунь.eps` in these directories, in order, and uses the first one found:

1. each `--library-path DIR`, in the order given;
2. each directory of the environment variable `EPSILON_LIB`, separated by
   colons;
3. the default directory, `lib/` of the source tree as an absolute path,
   fixed by `make`. Running `epsilon` with no arguments prints it.

The name must match exactly, case included; `нужно катунь;` is
`E_FEATURE_UNKNOWN`, with a hint naming `Катунь`. The statements of the
needed file are placed before the program's own, files it needs first, each
file once ([docs/program-header.md](docs/program-header.md#needing-a-file)).
`--print-config` lists what was loaded and from where:

```sh
$ ./build/epsilon --print-config --library-path lib sum.eps
language: Эпсилон-1972
machine: ФЭСМ-4 (default)
extensions: строки-1
services: (none)
libraries: Катунь-1 (lib/Катунь.eps), строки-1 (lib/строки.eps)
backend: vm
```

The one library that comes with the translator is Катунь,
[lib/Катунь.eps](lib/Катунь.eps), the output library of
[docs/katun.md](docs/katun.md).

### Writing a library

There is no library kind of file. Any `.eps` or `.эпс` file can be needed, and can
still be checked on its own. The names it offers are ordinary names; names
beginning with `ь` are private to the file, so they never meet the names of
the program or of another library. A name used in two files is one name, and
declaring it again in another file is `E_DUP_NAME`. Save this as
`Квадрат.eps`:

```epsilon
библиотека Квадрат-1;
описание "квадрат числа";
начало
замкнутая процедура КВАДРАТ(ьх);
начало
    КВ:=ьх×ьх
конец
конец*
```

and this as `sq.eps`:

```epsilon
нужно Квадрат, Катунь;
начало
    КВАДРАТ(12); ЧИСЛО(0, 0, КВ); СТРОКА;
    стоп
конец*
```

```sh
$ ./build/epsilon run --library-path . sq.eps
144
$ EPSILON_LIB=. ./build/epsilon run sq.eps
144
```

The entry `библиотека Квадрат-1;` is optional. It gives the file a version,
so that `нужно Квадрат-1;` can ask for it, and it must name the file it is in.
A library does not end in `стоп`: run on its own it fails with
`R_FELL_OFF_END`, as any program does that reaches `конец*`.

## Documents

All documents are listed in [docs/README.md](docs/README.md). The main ones:

- [EPSILON Language Specification v0.4](docs/EPSILON-Language-Specification-v0.4.md)
- [EPSILON Profiles and Extensions v0.4](docs/EPSILON-Profiles-and-Extensions-v0.4.md)
- [Upstream documents](docs/upstream.md): how this project reads those two,
  and where it differs from them
- [The program header](docs/program-header.md): what may stand before
  `начало`
- [Machines](docs/machines.md): what a machine is, command sets, and how
  backends relate to machines
- [Source text](docs/source-text.md): encoding, reserved words in both
  languages, ASCII aliases, spaces inside names and numbers
- [The translator](docs/translator.md): the resolved configuration, rules
  and limits on every machine, diagnostics and exit codes
- [The ФЭСМ-4 machine](docs/fesm.md): word size, arithmetic range, memory,
  machine commands, data words, failure codes, and what a ФЭСМ backend must
  provide
- [Strings](docs/strings.md): the `строки` extension and stored texts
- [Katun](docs/katun.md): the output library `Катунь`
- [The intermediate representation](docs/ir.md): what `epsilon ir` prints and
  the instructions a backend must implement
