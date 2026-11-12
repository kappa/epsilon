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

EPSILON has no `print`, so ask the VM to show storage after `стоп`:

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
failure (or a write error on standard output), 64 usage error.

## Usage

```
epsilon check  [options] FILE     translate and run every static check, without executing; print nothing on success
epsilon run    [options] FILE     translate, execute on the selected backend
epsilon ir     [options] FILE     print the IR
epsilon tokens [--expanded] [options] FILE    one token per line: LINE:COL KIND text
epsilon --print-config [options] [FILE]    print the configuration, with FILE's header if given

--machine ID        default ФЭСМ; also М220, БЭСМ6, Минск22
--need ID           as if the header said нужно ID; always fails: no feature exists yet
--strict-1972       reject ASCII aliases and any header
--backend NAME      default vm
--dump A,B,…        (run) after стоп print NAME=decimal per line, in the given order; undefined cell prints NAME=<undefined>
--memory WORDS      --max-steps N
```

Options may come before or after FILE. Operators are written in Unicode (`−`
`×` `∨` `↑` `∈` …); ASCII aliases such as `-` and `*` are accepted unless
`--strict-1972` is given. The machines `М220`, `БЭСМ6` and `Минск22` check
historical restrictions but do not execute:

```sh
$ ./build/epsilon run --machine М220 sum.eps
sum.eps:1:1: profile error[P_NO_BACKEND]: profile 'М220' is check-only; it has no backend to run the program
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
each machine exists at version 1. The header words are not reserved after
`начало`. `--print-config` shows what a header resolves to:

```sh
$ ./build/epsilon --print-config sum.eps
language: Эпсилон-1972
machine: ФЭСМ-1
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

No feature exists yet, so a program cannot need one: every `нужно` fails.

```sh
$ printf 'нужно строки;\nначало стоп конец*\n' > need.eps
$ ./build/epsilon check need.eps
need.eps:1:7: error[E_FEATURE_UNKNOWN]: unknown feature 'строки'
```

The entry `библиотека`, needing a file, `--library-path` and private `ь`
names are described in the header document but not yet implemented.

## Documents

All documents are listed in [docs/README.md](docs/README.md). The main ones:

- [EPSILON Language Specification v0.1](docs/EPSILON-Language-Specification-v0.1.md)
- [EPSILON Profiles and Extensions v0.1](docs/EPSILON-Profiles-and-Extensions-v0.1.md)
- [The program header](docs/program-header.md): what may stand before
  `начало`
- [The ФЭСМ-1 machine](docs/fesm.md): word size, arithmetic range, memory,
  failure codes and source encoding of this implementation
- [The intermediate representation](docs/ir.md): what `epsilon ir` prints and
  what a backend must implement
