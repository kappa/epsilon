#!/bin/sh
# Runs every tests/corpus/GROUP/NAME.eps against its NAME.expect:
#   args: ARGS        (one)  BIN ARGS NAME.eps is run
#   exit: N           (one)  expected exit status
#   stdout: TEXT      (any)  together, the exact stdout, one line each
#   stderr: SUBSTRING (any)  each must occur in stderr
#   source: REF       (any)  page or section reference; not checked
# A file NAME.in beside the program is its standard input; without one the input is empty.
# A file NAME.out beside the program is the exact stdout, in place of 'stdout:' lines; for output that is not lines of text.
# Usage: sh tests/run_corpus.sh BIN

if [ $# -ne 1 ]; then echo "usage: $0 BIN" >&2; exit 64; fi
bin=$1
corpus=$(dirname "$0")/corpus
unset EPSILON_LIB
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT

passed=0 failed=0

fail() { echo "FAIL $name: $1"; failed=$((failed + 1)); }

for eps in "$corpus"/*/*.eps; do
    base=${eps%.eps}
    name=${base#"$corpus"/}
    expect=$base.expect
    if [ ! -f "$expect" ]; then fail "missing $name.expect"; continue; fi

    nargs=0 nexit=0 args= want_exit= bad=
    : > "$tmp/want_out"
    : > "$tmp/want_err"
    while IFS= read -r line || [ -n "$line" ]; do
        case $line in
        "args: "*)   args=${line#args: }; nargs=$((nargs + 1)) ;;
        "exit: "*)   want_exit=${line#exit: }; nexit=$((nexit + 1)) ;;
        "stdout: "*) printf '%s\n' "${line#stdout: }" >> "$tmp/want_out" ;;
        "stderr: "*) printf '%s\n' "${line#stderr: }" >> "$tmp/want_err" ;;
        "source: "*) ;;
        *)           bad="unrecognised line '$line'" ;;
        esac
    done < "$expect"
    [ "$nargs" -eq 1 ] || bad=${bad:-"needs exactly one 'args:' line"}
    [ "$nexit" -eq 1 ] || bad=${bad:-"needs exactly one 'exit: ' line"}
    if [ -n "$bad" ]; then fail "$name.expect: $bad"; continue; fi

    [ -f "$base.out" ] && cp "$base.out" "$tmp/want_out"
    input=/dev/null
    [ -f "$base.in" ] && input=$base.in
    # shellcheck disable=SC2086  # args are split into words on purpose
    "$bin" $args "$eps" < "$input" > "$tmp/out" 2> "$tmp/err"
    status=$?

    reason=
    [ "$status" = "$want_exit" ] || reason="exit $status, want $want_exit"
    cmp -s "$tmp/out" "$tmp/want_out" || reason="${reason:+$reason; }stdout differs: got '$(cat "$tmp/out")'"
    while IFS= read -r sub; do
        grep -qF -e "$sub" "$tmp/err" || reason="${reason:+$reason; }stderr lacks '$sub'"
    done < "$tmp/want_err"

    if [ -n "$reason" ]; then
        fail "$reason"
        sed 's/^/    stderr: /' "$tmp/err"
    else
        passed=$((passed + 1))
    fi
done

echo "$passed passed, $failed failed"
[ "$failed" -eq 0 ]
