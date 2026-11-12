# epsilon

A translator for EPSILON as reconstructed from its 1972 reference manual (see
the language specification below). It checks reference-language source and
runs it on a deterministic 45-bit virtual machine, the `portable-45` profile.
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
epsilon --print-config [options]

--profile NAME      default portable-45
--strict-1972       reject ASCII aliases
--backend NAME      default vm
--dump A,B,…        (run) after стоп print NAME=decimal per line, in the given order; undefined cell prints NAME=<undefined>
--memory WORDS      --max-steps N
--extension ID      always fails: no extensions exist yet
```

Options may come before or after FILE. Operators are written in Unicode (`−`
`×` `∨` `↑` `∈` …); ASCII aliases such as `-` and `*` are accepted unless
`--strict-1972` is given. Profiles `m220`, `besm6` and `minsk22` check
historical restrictions but do not execute.

## Documents

All documents are listed in [docs/README.md](docs/README.md). The main ones:

- [EPSILON Language Specification v0.1](docs/EPSILON-Language-Specification-v0.1.md)
- [EPSILON Profiles and Extensions v0.1](docs/EPSILON-Profiles-and-Extensions-v0.1.md)
- [The portable-45@0.1 profile](docs/portable-45.md): word size, arithmetic
  range, memory, failure codes and source encoding of this implementation
- [The intermediate representation](docs/ir.md): what `epsilon ir` prints and
  what a backend must implement
