#!/bin/sh
# CLI rules the corpus cannot express: option parsing, usage errors, output formats.
# Usage: sh tests/test_cli.sh BIN

if [ $# -ne 1 ]; then echo "usage: $0 BIN" >&2; exit 64; fi
bin=$1
corpus=$(dirname "$0")/corpus
sum=$corpus/core-1972/sum55.eps
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT

passed=0 failed=0

# expect NAME STATUS ARGS...: runs BIN ARGS, compares the exit status; stdout is left in $tmp/out.
expect() {
    name=$1 want=$2
    shift 2
    "$bin" "$@" > "$tmp/out" 2> "$tmp/err"
    status=$?
    if [ "$status" = "$want" ]; then
        passed=$((passed + 1))
        return 0
    fi
    echo "FAIL $name: exit $status, want $want"
    sed 's/^/    stderr: /' "$tmp/err"
    failed=$((failed + 1))
    return 1
}

# stdout_is NAME TEXT: the stdout of the last expect is exactly TEXT.
stdout_is() {
    printf '%s\n' "$2" > "$tmp/want"
    if cmp -s "$tmp/out" "$tmp/want"; then passed=$((passed + 1)); return; fi
    echo "FAIL $1: stdout differs: got '$(cat "$tmp/out")'"
    failed=$((failed + 1))
}

expect memory-empty     64 run --memory "" "$sum"
expect memory-nondigit  64 run --memory x "$sum"
expect memory-zero      64 run --memory 0 "$sum"
expect memory-overflow  64 run --memory 18446744073709551616 "$sum"
expect max-steps-bad    64 run --max-steps x "$sum"
expect missing-file     64 run
expect unknown-command  64 frob "$sum"
expect unknown-option   64 check --frob "$sum"
expect unknown-profile  64 check --profile pdp11 "$sum"
expect unknown-backend  64 check --backend js "$sum"
expect unreadable-file  64 check "$tmp/no-such-file.eps"
expect unknown-dump     64 run --dump nosuch "$sum"

expect options-after-file 0 run "$sum" --dump s &&
    stdout_is options-after-file 's=55'

expect print-config 0 --print-config &&
    stdout_is print-config 'specification: epsilon-1972-draft-0.1
profile: portable-45@0.1 (default)
extensions: (none)
services: (none)
libraries: (none)
backend: vm'

expect print-config-check-only 0 --print-config --profile m220 &&
    stdout_is print-config-check-only 'specification: epsilon-1972-draft-0.1
profile: m220@0.1
extensions: (none)
services: (none)
libraries: (none)
backend: (none)'

if [ -e /dev/full ]; then
    "$bin" run --dump s "$sum" > /dev/full 2> "$tmp/err"
    status=$?
    if [ "$status" = 2 ] && grep -q "write error on standard output" "$tmp/err"; then
        passed=$((passed + 1))
    else
        echo "FAIL stdout-write-error: exit $status, want 2 and a write error message"
        failed=$((failed + 1))
    fi
fi

printf "начало код 'x'=1; стоп конец*\n" > "$tmp/quoted.eps"
if expect tokens-quoted 0 tokens "$tmp/quoted.eps"; then
    if grep -qx "1:[0-9]* QUOTED 'x'" "$tmp/out"; then
        passed=$((passed + 1))
    else
        echo "FAIL tokens-quoted: no QUOTED 'x' line in: $(cat "$tmp/out")"
        failed=$((failed + 1))
    fi
fi

echo "$passed passed, $failed failed"
[ "$failed" -eq 0 ]
