# epsilon

A translator for EPSILON as reconstructed from its 1972 reference manual (see
the language specification below). It checks reference-language source and
runs it on ФЭСМ, a deterministic 45-bit virtual machine.
Pure C11, no dependencies.

## Build

```sh
make            # builds build/epsilon with cc
make test       # sanitized unit tests (needs clang) and the conformance corpus
```

## Try it

Save this as `sum.eps` (UTF-8):

```epsilon
начало
    i:=0;
    s:=0;
М1: i:=i+1;
    s:=s+i;
    i<10? да М1;
    стоп
конец*
```

Ask the VM to show storage after `стоп`:

```sh
$ ./build/epsilon run --dump s sum.eps
s=55
```

Errors carry a stable code and a location:

```sh
$ printf 'начало x:=−1; стоп конец*' > neg.eps
$ ./build/epsilon check neg.eps
neg.eps:1:11: error[E_SYNTAX]: expected a number, code name or value name, found '−'
```

Exit codes: 0 `стоп` reached or check passed, 1 translation error, 2 runtime
failure (or a write error on standard output), 64 usage error. A failed
write to standard output gives 2 even if the program saw it in the printer's
result, handled it and reached `стоп`.

## Printing

EPSILON has no `print` statement. A program prints with the machine command
`(1, x, 0, r)` of ФЭСМ-2, which sends the character whose code point is `x`
to standard output and sets `r` to 0, or to 1 once output has failed
([docs/fesm.md](docs/fesm.md#machine-commands)). Save this as `digits.eps`:

```epsilon
начало
    c:=48;
Ц:  (1, c, 0, r);
    c:=c+1;
    c≤57? да Ц;
    (1, 10, 0, r);
    стоп
конец*
```

```sh
$ ./build/epsilon run digits.eps
0123456789
```

Output is sent a line at a time, on each line break (code point 10), and at
the end of the run; it may also be sent earlier, when the output buffer fills. A value that is not a Unicode scalar value is
`R_BAD_CHARACTER`.

## Usage

```
epsilon check  [options] FILE     translate and run every static check, without executing; print nothing on success
epsilon run    [options] FILE     translate, execute on the selected backend
epsilon ir     [options] FILE     print the IR
epsilon tokens [--expanded] [options] FILE    one token per line: LINE:COL KIND text
epsilon --print-config [options] [FILE]    print the configuration, with FILE's header if given

--machine ID        default ФЭСМ; also М220, БЭСМ6, Минск22
--need ID           as if the header said нужно ID; the one feature is строки
--strict-1972       reject ASCII aliases and any header
--backend NAME      default: the machine's; vm for ФЭСМ
--dump A,B,…        (run) after стоп print NAME=decimal per line, in the given order; undefined cell prints NAME=<undefined>
--memory WORDS      --max-steps N
```

Options may come before or after FILE. Operators are written in Unicode (`−`
`×` `∨` `↑` `∈` …); ASCII aliases such as `-` and `*` are accepted unless
`--strict-1972` is given. The machines `М220`, `БЭСМ6` and `Минск22` check
historical restrictions but do not execute:

```sh
$ ./build/epsilon run --machine М220 sum.eps
sum.eps:1:1: profile error[P_NO_BACKEND]: machine 'М220-1' is check-only; it has no backend to run the program
```

## Header

A program may begin with a header before `начало`, saying what it is about
and which machine it is written for ([docs/program-header.md](docs/program-header.md)).
Add one to `sum.eps`:

```epsilon
описание "сумма чисел от 1 до 10";
машина ФЭСМ;
начало
    i:=0;
    s:=0;
М1: i:=i+1;
    s:=s+i;
    i<10? да М1;
    стоп
конец*
```

The entries are `язык` (only `Эпсилон-1972`; first if present), `машина`,
`описание` or `описания` (one or more strings) and `нужно`. Every entry is
optional. An id is a bare name with an optional version, `М220` or `М220-1`;
ФЭСМ exists at version 2, the other machines at version 1. The header words are not reserved after
`начало`. `--print-config` shows what a header resolves to:

```sh
$ ./build/epsilon --print-config sum.eps
language: Эпсилон-1972
machine: ФЭСМ-2
extensions: (none)
services: (none)
libraries: (none)
backend: vm
```

The header and the command line must agree:

```sh
$ ./build/epsilon check --machine М220 sum.eps
sum.eps:2:8: error[E_FEATURE_CONFLICT]: the header selects machine 'ФЭСМ', the command line 'М220'
```

`нужно` selects features. The one that exists is the extension `строки`
([docs/strings.md](docs/strings.md)): it lets the program text contain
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
    (1, S[i], 0, r);
    i≤n? да Ц;
    (1, 10, 0, r);
    стоп
конец*
```

```sh
$ ./build/epsilon run hello.eps
привет
```

Assigning the string to the list header `S` makes `S[1]` the length and
`S[2]`… the characters. Without `нужно строки` (or `--need строки`) a
double quote after `начало` is an error:

```sh
$ sed 1d hello.eps > nohdr.eps
$ ./build/epsilon check nohdr.eps
nohdr.eps:3:8: error[E_BAD_CHAR]: the character '"' is not an EPSILON symbol
```

Any other name after `нужно` is `E_FEATURE_UNKNOWN`. The entry
`библиотека`, needing a file, `--library-path`, private `ь` names and the
`Катунь` library are described in the documents but not yet implemented.

## Documents

All documents are listed in [docs/README.md](docs/README.md). The main ones:

- [EPSILON Language Specification v0.1](docs/EPSILON-Language-Specification-v0.1.md)
- [EPSILON Profiles and Extensions v0.1](docs/EPSILON-Profiles-and-Extensions-v0.1.md)
- [The program header](docs/program-header.md): what may stand before
  `начало`
- [Machines](docs/machines.md): what a machine is, command sets, and how
  backends relate to machines
- [The ФЭСМ-2 machine](docs/fesm.md): word size, arithmetic range, memory,
  machine commands, failure codes and source encoding of this implementation,
  and what a ФЭСМ backend must provide
- [Strings](docs/strings.md): the `строки` extension and stored texts
- [The intermediate representation](docs/ir.md): what `epsilon ir` prints and
  the instructions a backend must implement
