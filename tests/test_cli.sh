#!/bin/sh
# CLI rules the corpus cannot express: option parsing, usage errors, output formats.
# Usage: sh tests/test_cli.sh BIN

if [ $# -ne 1 ]; then echo "usage: $0 BIN" >&2; exit 64; fi
bin=$1
corpus=$(dirname "$0")/corpus
sum=$corpus/core-1972/sum55.eps
unset EPSILON_LIB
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

# has NAME FILE TEXT: FILE (out or err of the last expect) contains TEXT.
has() {
    if grep -qF -- "$3" "$tmp/$2"; then passed=$((passed + 1)); return; fi
    echo "FAIL $1: $2 lacks '$3': got '$(cat "$tmp/$2")'"
    failed=$((failed + 1))
}

# has_line NAME TEXT: some line of the stdout of the last expect is exactly TEXT.
has_line() {
    if grep -qxF -- "$2" "$tmp/out"; then passed=$((passed + 1)); return; fi
    echo "FAIL $1: no stdout line '$2' in: $(cat "$tmp/out")"
    failed=$((failed + 1))
}

# has_prefix NAME TEXT: some line of the stdout of the last expect starts with TEXT.
has_prefix() {
    if cut -c1-${#2} "$tmp/out" | grep -qxF -- "$2"; then passed=$((passed + 1)); return; fi
    echo "FAIL $1: no stdout line starting '$2' in: $(cat "$tmp/out")"
    failed=$((failed + 1))
}

# line_is NAME N TEXT: line N of the stdout of the last expect is exactly TEXT.
line_is() {
    got=$(sed -n "$2p" "$tmp/out")
    if [ "$got" = "$3" ]; then passed=$((passed + 1)); return; fi
    echo "FAIL $1: stdout line $2 is '$got', want '$3'"
    failed=$((failed + 1))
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
expect unreadable-file  64 check "$tmp/no-such-file.eps"
expect unknown-dump     64 run --dump nosuch "$sum"

expect options-after-file 0 run "$sum" --dump s &&
    stdout_is options-after-file 's=55'

printf 'машина М220; описание "а"; начало стоп конец*\n' > "$tmp/hdr.eps"
hdr=$tmp/hdr.eps
printf 'нужна x; начало\n' > "$tmp/badhdr.eps"

expect old-profile-option   64 check --profile ФЭСМ "$sum"
expect old-extension-option 64 check --extension x "$sum"
expect bad-id               64 check --machine 'ФЭСМ - 1' "$sum"
expect need-with-strict     64 check --strict-1972 --need строки "$sum"
expect unknown-machine       1 check --machine pdp11 "$sum" &&
    has unknown-machine err 'command line: error[E_FEATURE_UNKNOWN]'
expect unknown-need          1 check --need Котунь "$sum" &&
    has unknown-need err 'command line: error[E_FEATURE_UNKNOWN]'
expect machine-flag          1 run --machine М220 "$sum" &&
    has machine-flag err M_NO_BACKEND

expect print-config 0 --print-config &&
    stdout_is print-config 'language: Эпсилон-1972
machine: ФЭСМ-4 (default)
extensions: (none)
services: (none)
libraries: (none)
backend: vm'

expect old-version 1 check --machine ФЭСМ-1 "$sum" &&
    has old-version err E_FEATURE_UNKNOWN
expect replaced-version 1 check --machine ФЭСМ-2 "$sum" &&
    has replaced-version err E_FEATURE_UNKNOWN

printf 'начало (1,63,1,r); (2,0,0,c); (1,c,1,r); (1,10,1,r); (2,0,0,e); стоп конец*\n' > "$tmp/reader.eps"
if printf 'Q' | "$bin" run --dump e "$tmp/reader.eps" > "$tmp/out" 2> "$tmp/err"; then
    passed=$((passed + 1)); line_is reader 1 '?Q' && line_is reader 2 'e=1114112'
else
    echo "FAIL reader: exit $?"; failed=$((failed + 1))
fi
printf 'начало (2,0,0,e); стоп конец*\n' > "$tmp/reader0.eps"
if "$bin" run --dump e "$tmp/reader0.eps" < /dev/null > "$tmp/out" 2> "$tmp/err"; then
    passed=$((passed + 1)); line_is reader-empty 1 'e=1114112'
else
    echo "FAIL reader-empty: exit $?"; failed=$((failed + 1))
fi

printf 'машина М220; начало стоп конец*\n' > "$tmp/m220.eps"
m220=$tmp/m220.eps
expect header-machine-no-backend 1 run "$m220" &&
    has header-machine-no-backend err M_NO_BACKEND
expect backend-wrong-machine 64 run --backend vm "$m220"
expect backend-unknown       64 run --backend js "$sum"
expect ir-backend-wrong-machine 64 ir --backend vm "$m220"
expect check-needs-no-backend 0 check "$m220"

expect print-config-machine 0 --print-config --machine М220 &&
    line_is print-config-machine 2 'machine: М220-1' &&
    line_is print-config-machine 6 'backend: (none)'
expect print-config-backend-wrong-machine 64 --print-config --backend vm --machine М220

expect print-config-file 0 --print-config "$hdr" &&
    line_is print-config-file 2 'machine: М220-1' &&
    line_is print-config-file 6 'backend: (none)'

expect print-config-bad-file 1 --print-config "$tmp/badhdr.eps" &&
    has print-config-bad-file err E_HEADER_UNKNOWN

printf 'машина М220; начало x:=; стоп конец*\n' > "$tmp/badbody.eps"
expect print-config-bad-body 0 --print-config "$tmp/badbody.eps" &&
    line_is print-config-bad-body 2 'machine: М220-1'

expect two-unknown-needs 1 check --need Котунь --need Нигде "$sum" &&
    has two-unknown-needs err "'Котунь'"

printf 'нужно строки; начало x:="да"; стоп конец*\n' > "$tmp/strings.eps"
expect print-config-strings 0 --print-config "$tmp/strings.eps" &&
    line_is print-config-strings 3 'extensions: строки-1'
expect check-strings 0 check "$tmp/strings.eps"

printf 'машина М220;' > "$tmp/no-begin.eps"
expect print-config-no-begin 1 --print-config "$tmp/no-begin.eps" &&
    has print-config-no-begin err E_SYNTAX

printf 'библиотека Малая-2; начало стоп конец*\n' > "$tmp/Малая.eps"
expect library-name-matches 0 check "$tmp/Малая.eps"
cp "$tmp/Малая.eps" "$tmp/Другая.eps"
expect library-name-differs 1 check "$tmp/Другая.eps" &&
    has library-name-differs err E_LIBRARY

printf 'нужно Б; начало стоп конец*\n' > "$tmp/need.eps"
need=$tmp/need.eps
expect library-path 0 run --library-path tests/lib/c --dump бб "$need" &&
    stdout_is library-path 'бб=2'
if env EPSILON_LIB=tests/lib/nowhere:tests/lib/c "$bin" run --dump бб "$need" > "$tmp/out" 2> "$tmp/err" &&
   [ "$(cat "$tmp/out")" = 'бб=2' ]; then
    passed=$((passed + 1))
else
    echo "FAIL library-env: stdout '$(cat "$tmp/out")', stderr '$(cat "$tmp/err")'"
    failed=$((failed + 1))
fi
expect library-missing 1 check "$need" &&
    has library-missing err E_FEATURE_UNKNOWN
expect need-flag 0 run --library-path tests/lib/c --need Б --dump бб "$sum" &&
    stdout_is need-flag 'бб=2'
expect print-config-needed 0 --print-config --library-path tests/lib/c "$need" &&
    line_is print-config-needed 5 'libraries: В-3 (tests/lib/c/В.eps; needed by Б), Б-1 (tests/lib/c/Б.eps)'
printf 'нужно строки; начало ДлинаТекста("два"); стоп конец*\n' > "$tmp/two-parts.eps"
expect feature-two-parts 0 run --library-path tests/lib/d --dump длина "$tmp/two-parts.eps" &&
    stdout_is feature-two-parts 'длина=3'
expect print-config-two-parts 0 --print-config --library-path tests/lib/d "$tmp/two-parts.eps" &&
    line_is print-config-two-parts 3 'extensions: строки-1' &&
    line_is print-config-two-parts 5 'libraries: строки-1 (tests/lib/d/строки.eps)'
mkdir -p "$tmp/own" "$tmp/twice"
printf 'библиотека строки-1; описание "сам файл"; начало x:="а"; стоп конец*\n' > "$tmp/own/строки.eps"
expect feature-file-alone 0 check "$tmp/own/строки.eps"
printf 'библиотека строки-1; описание "дважды"; нужно строки; начало конец*\n' > "$tmp/twice/строки.eps"
expect feature-file-needs-itself 1 check --library-path "$tmp/twice" "$tmp/two-parts.eps" &&
    has feature-file-needs-itself err E_FEATURE_DEPENDENCY
# Input that is not a character: U+FFFD unless the machine is told to report it (docs/fesm.md).
printf 'нужно ВводВывод; начало ВВОД СИМВОЛА(a); s:=СВВ; ВВОД СИМВОЛА(b); стоп конец*\n' > "$tmp/undec.eps"
if printf '\377A' | "$bin" run --dump a,s,b "$tmp/undec.eps" > "$tmp/out" 2> "$tmp/err" &&
   [ "$(cat "$tmp/out")" = 'a=65533
s=0
b=65' ] && printf '\377A' | "$bin" run --undecodable stop --dump a,s,b "$tmp/undec.eps" > "$tmp/out" 2> "$tmp/err" &&
   [ "$(cat "$tmp/out")" = 'a=1114112
s=2
b=65' ]; then
    passed=$((passed + 1))
else
    echo "FAIL undecodable: stdout '$(cat "$tmp/out")', stderr '$(cat "$tmp/err")'"
    failed=$((failed + 1))
fi
expect undecodable-bad-value 64 run --undecodable maybe "$sum"
expect undecodable-only-run 64 check --undecodable stop "$sum"

# Channel 2 is the standard error (docs/fesm.md, "Channels").
printf 'нужно ВводВывод, строки; начало КАНАЛ ВЫВОДА(2); ВЫВОД СТРОКИ("беда"); КАНАЛ ВЫВОДА(1); ВЫВОД СТРОКИ("дело"); стоп конец*\n' > "$tmp/err.eps"
expect channel-stderr 0 run "$tmp/err.eps" &&
    stdout_is channel-stderr 'дело' && has channel-stderr err 'беда'

printf 'нужно Сам; начало стоп конец*\n' > "$tmp/Сам.eps"
expect need-itself 1 check --library-path "$tmp" "$tmp/Сам.eps" &&
    has need-itself err E_FEATURE_DEPENDENCY

printf 'нужно Личная; начало ьн:=1; стоп конец*\n' > "$tmp/private.eps"
expect private-dump 0 run --library-path tests/lib/c --dump ьн "$tmp/private.eps" &&
    stdout_is private-dump 'ьн=1'
expect private-tokens 0 tokens --library-path tests/lib/c "$tmp/private.eps" &&
    line_is private-tokens 5 '1:22 NAME ьн' && line_is private-tokens 11 '1:39 STAR *' && line_is private-tokens 12 ''

printf 'начало id list := 5;\nстоп конец*\n' > "$tmp/spaced.eps"
expect spaced-dump 0 run --dump "id list" "$tmp/spaced.eps" && stdout_is spaced-dump 'idlist=5'
expect spaced-dump-joined 0 run --dump idlist "$tmp/spaced.eps" && stdout_is spaced-dump-joined 'idlist=5'
expect spaced-tokens 0 tokens "$tmp/spaced.eps" &&
    line_is spaced-tokens 2 '1:8 NAME id' && line_is spaced-tokens 3 '1:11 NAME list'
expect spaced-tokens-expanded 0 tokens --expanded "$tmp/spaced.eps" &&
    line_is spaced-tokens-expanded 2 '1:8 NAME idlist' && line_is spaced-tokens-expanded 3 '1:16 ASSIGN :='

expect katun-checks-alone 0 check lib/Катунь.eps
expect katun-runs-alone 2 run lib/Катунь.eps &&
    has katun-runs-alone err R_FELL_OFF_END
expect katun-config 0 --print-config "$corpus/lib-katun/sum.eps" &&
    has_line katun-config 'extensions: строки-1' && has_prefix katun-config 'libraries: ВводВывод-1 (' && has katun-config out 'needed by Катунь), Катунь-1 ('

# chain DIR N: DIR/Ц1.eps … DIR/ЦN.eps, each needing the next; DIR/chain.eps needs Ц1.
chain() {
    mkdir -p "$1"
    i=1
    while [ "$i" -lt "$2" ]; do
        printf 'нужно Ц%d; начало конец*\n' $((i + 1)) > "$1/Ц$i.eps"
        i=$((i + 1))
    done
    printf 'начало конец*\n' > "$1/Ц$2.eps"
    printf 'нужно Ц1; начало стоп конец*\n' > "$1/chain.eps"
}
chain "$tmp/deep" 257
expect need-too-deep 1 check --library-path "$tmp/deep" "$tmp/deep/chain.eps" &&
    has need-too-deep err E_FEATURE_DEPENDENCY && has need-too-deep err 'more than 256 levels deep'
chain "$tmp/shallow" 256
expect need-deep 0 check --library-path "$tmp/shallow" "$tmp/shallow/chain.eps"

expect library-path-empty 64 check --library-path "" "$sum"

printf 'нужно Папка; начало стоп конец*\n' > "$tmp/folder.eps"
expect need-directory 1 check --library-path tests/lib/a "$tmp/folder.eps" &&
    has need-directory err "'tests/lib/a/Папка.eps' is not a regular file"

long=ДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДДД
mkdir "$tmp/long"
printf 'нужно Нет; начало конец*\n' > "$tmp/long/$long.eps"
printf 'нужно %s; начало стоп конец*\n' "$long" > "$tmp/long.eps"
expect need-long-name 1 check --library-path "$tmp/long" "$tmp/long.eps" &&
    has need-long-name err "'$long' needs unknown feature 'Нет'"

expect tokens-needed-file 0 tokens --expanded --library-path tests/lib/c "$need" &&
    line_is tokens-needed-file 1 '1:10 BEGIN начало' &&
    line_is tokens-needed-file 2 'tests/lib/c/В.eps:1:24 NAME вв'

mkdir "$tmp/one" "$tmp/two"
printf 'начало слово общ[3]; общ:=1 конец*\n' > "$tmp/one/Общий.eps"
if ln -s "$tmp/one/Общий.eps" "$tmp/two/Ссылка.eps" 2> /dev/null; then
    printf 'нужно Общий, Ссылка; начало стоп конец*\n' > "$tmp/link.eps"
    expect need-through-link 0 run --library-path "$tmp/one" --library-path "$tmp/two" --dump общ "$tmp/link.eps" &&
        stdout_is need-through-link 'общ=1'
fi
mkdir "$tmp/named"
printf 'библиотека Низ-1; начало конец*\n' > "$tmp/named/Низ.eps"
if ln -s Низ.eps "$tmp/named/Ссылка.eps" 2> /dev/null; then
    printf 'нужно Низ, Ссылка; начало стоп конец*\n' > "$tmp/low-first.eps"
    expect link-misnamed-second 1 check --library-path "$tmp/named" "$tmp/low-first.eps" &&
        has link-misnamed-second err 'low-first.eps:1:12: error[E_LIBRARY]'
    printf 'нужно Ссылка, Низ; начало стоп конец*\n' > "$tmp/link-first.eps"
    expect link-misnamed-first 1 check --library-path "$tmp/named" "$tmp/link-first.eps" &&
        has link-misnamed-first err 'E_LIBRARY' && has link-misnamed-first err 'Ссылка.eps'
    printf 'нужно Ссылка; начало стоп конец*\n' > "$tmp/link-alone.eps"
    expect link-misnamed-alone 1 check --library-path "$tmp/named" "$tmp/link-alone.eps" &&
        has link-misnamed-alone err 'E_LIBRARY'
fi

expect tokens-header 0 tokens "$hdr" &&
    line_is tokens-header 2 '1:8 NAME М220' &&
    has_line tokens-header '1:23 STRING "а"'

if [ -e /dev/full ]; then
    "$bin" run --dump s "$sum" > /dev/full 2> "$tmp/err"
    status=$?
    if [ "$status" = 2 ] && grep -q "write error on standard output" "$tmp/err"; then
        passed=$((passed + 1))
    else
        echo "FAIL stdout-write-error: exit $status, want 2 and a write error message"
        failed=$((failed + 1))
    fi

    # The printer's failure reaches the program at the line break: R_DIV_ZERO, not R_NEGATIVE.
    cat > "$tmp/printer.eps" <<'EOF'
начало
    (1,65,1,a); (1,10,1,b);
    a=1? да Рано;
    b=1? да Отказ;
    стоп;
Рано:  x:=1; y:=x-2;
Отказ: z:=0; y:=1/z
конец*
EOF
    "$bin" run "$tmp/printer.eps" > /dev/full 2> "$tmp/err"
    status=$?
    if [ "$status" = 2 ] && grep -q R_DIV_ZERO "$tmp/err" && ! grep -q R_NEGATIVE "$tmp/err"; then
        passed=$((passed + 1))
    else
        echo "FAIL printer-write-error: exit $status, want 2 and R_DIV_ZERO only: $(cat "$tmp/err")"
        failed=$((failed + 1))
    fi

    # Standard input is not a terminal here, so a read does not transmit what was printed:
    # the printer's failure is not yet known to the command after the read.
    printf 'начало (1,65,1,a); (2,0,0,c); (1,66,1,b); b=1? да Д; стоп; Д: z:=0; y:=1/z конец*\n' > "$tmp/noflush.eps"
    "$bin" run "$tmp/noflush.eps" < /dev/null > /dev/full 2> "$tmp/err"
    status=$?
    if [ "$status" = 2 ] && grep -q "write error on standard output" "$tmp/err" && ! grep -q R_DIV_ZERO "$tmp/err"; then
        passed=$((passed + 1))
    else
        echo "FAIL no-flush-before-read: exit $status: $(cat "$tmp/err")"
        failed=$((failed + 1))
    fi

    # Closing a file that cannot write what it holds: СВВ 3, and output is back on the standard stream.
    printf 'нужно ВводВывод, строки; начало ФАЙЛ("/dev/full", ДЛЯ ЗАПИСИ, к); КАНАЛ ВЫВОДА(к); ВЫВОД СИМВОЛА(65); ЗАКРЫТЬ ФАЙЛ(к); з:=СВВ; ВЫВОД СТРОКИ("дальше"); стоп конец*\n' > "$tmp/close-fails.eps"
    expect close-fails 0 run --dump з "$tmp/close-fails.eps" &&
        line_is close-fails 1 'дальше' && line_is close-fails 2 'з=3'

    # A file still open at стоп is closed then; what it could not write is the write error, exit 2.
    printf 'нужно ВводВывод, строки; начало ФАЙЛ("/dev/full", ДЛЯ ЗАПИСИ, к); КАНАЛ ВЫВОДА(к); ВЫВОД СИМВОЛА(65); стоп конец*\n' > "$tmp/left-open.eps"
    "$bin" run "$tmp/left-open.eps" > "$tmp/out" 2> "$tmp/err"
    status=$?
    if [ "$status" = 2 ] && grep -q "write error on channel 3" "$tmp/err"; then
        passed=$((passed + 1))
    else
        echo "FAIL file-left-open-write-error: exit $status, want 2 and a write error message: $(cat "$tmp/err")"
        failed=$((failed + 1))
    fi

    printf 'нужно Катунь; начало ЧИСЛО(0,0,1); СТРОКА; СВ=2? да Д; стоп; Д: z:=0; y:=1/z конец*\n' > "$tmp/katun.eps"
    "$bin" run "$tmp/katun.eps" > /dev/full 2> "$tmp/err"
    status=$?
    if [ "$status" = 2 ] && grep -q R_DIV_ZERO "$tmp/err"; then
        passed=$((passed + 1))
    else
        echo "FAIL katun-printer-fails: exit $status, want 2 and R_DIV_ZERO: $(cat "$tmp/err")"
        failed=$((failed + 1))
    fi

    printf 'нужно ВводВывод; начало список A[2×45]; A[1]:=1; A[2]:=65; ВЫВОД СТРОКИ(A); СВВ=3? да Д; стоп; Д: z:=0; y:=1/z конец*\n' > "$tmp/vv.eps"
    "$bin" run "$tmp/vv.eps" > /dev/full 2> "$tmp/err"
    status=$?
    if [ "$status" = 2 ] && grep -q R_DIV_ZERO "$tmp/err"; then
        passed=$((passed + 1))
    else
        echo "FAIL output-printer-fails: exit $status, want 2 and R_DIV_ZERO: $(cat "$tmp/err")"
        failed=$((failed + 1))
    fi

    # After a failed СТРОКА the line is empty: 256 digits fit, and the next СТРОКА fails too.
    cat > "$tmp/katun-empties.eps" <<'EOF'
нужно Катунь;
начало
    ЧИСЛО(0,0,1); СТРОКА; СВ≠2? да Плохо;
    i:=0;
М1: i:=i+1; ЧИСЛО(0,0,7); СВ≠0? да Плохо; i<256? да М1;
    СТРОКА; СВ≠2? да Плохо;
    z:=0; y:=1/z;
    стоп;
Плохо: x:=1; y:=x-2
конец*
EOF
    "$bin" run "$tmp/katun-empties.eps" > /dev/full 2> "$tmp/err"
    status=$?
    if [ "$status" = 2 ] && grep -q R_DIV_ZERO "$tmp/err" && ! grep -q R_NEGATIVE "$tmp/err"; then
        passed=$((passed + 1))
    else
        echo "FAIL katun-failure-empties-line: exit $status, want 2 and R_DIV_ZERO only: $(cat "$tmp/err")"
        failed=$((failed + 1))
    fi
fi

# A closed pipe is a printer failure the program sees, not a signal that kills it.
cat > "$tmp/pipe.eps" <<'EOF'
начало
    (1,65,1,r); (1,10,1,r);
    i:=0;
М1: i:=i+1;
    (1,65,1,r); (1,10,1,r);
    r=1? да Отказ;
    i<20000? да М1;
    стоп;
Отказ: z:=0; y:=1/z
конец*
EOF
( "$bin" run --max-steps 1000000 "$tmp/pipe.eps" 2> "$tmp/err"; echo $? > "$tmp/status" ) | head -c 1 > /dev/null
status=$(cat "$tmp/status")
if [ "$status" = 2 ] && grep -q R_DIV_ZERO "$tmp/err" && ! grep -qi "broken pipe" "$tmp/err"; then
    passed=$((passed + 1))
else
    echo "FAIL closed-pipe: exit $status, want 2 and R_DIV_ZERO: $(cat "$tmp/err")"
    failed=$((failed + 1))
fi

# Output written before a runtime failure, even an unfinished line, comes first in a combined log.
printf 'начало (1,72,1,r); z:=0; y:=1/z конец*\n' > "$tmp/flush.eps"
"$bin" run "$tmp/flush.eps" > "$tmp/log" 2>&1
if [ "$(head -c 1 "$tmp/log")" = H ] && grep -q R_DIV_ZERO "$tmp/log"; then
    passed=$((passed + 1))
else
    echo "FAIL flush-before-failure: log is '$(cat "$tmp/log")'"
    failed=$((failed + 1))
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

# ESEL (docs/esel.md): what the compiler writes, followed by the sample's data, is the interpreter's input.
"$bin" run "$corpus/pr74/esel-compiler.eps" < "$corpus/pr74/esel-compiler.in" > "$tmp/esel"
tail -c 30 "$corpus/pr74/esel-interpreter.in" >> "$tmp/esel"   # five values, six bytes each
if cmp -s "$tmp/esel" "$corpus/pr74/esel-interpreter.in"; then
    passed=$((passed + 1))
else
    echo "FAIL esel-pipeline: the compiler's output is not the head of esel-interpreter.in"
    failed=$((failed + 1))
fi

# ir --lines: a line "; PATH:LINE" before the instructions of each source line, a needed file's among them
# under its file name alone; an open procedure's line says where it was called from.
printf 'нужно ВводВывод;\nначало\n    x:=1;\n    ВЫВОД СИМВОЛА(65);\n    ВВОД СИМВОЛА(y);\n    стоп\nконец*\n' > "$tmp/lines.eps"
expect ir-lines 0 ir --lines "$tmp/lines.eps" &&
    has_line ir-lines "; $tmp/lines.eps:3" &&
    if grep -q "^; ВводВывод.eps:[0-9]* from $tmp/lines.eps:5\$" "$tmp/out"; then passed=$((passed + 1)); else
        echo "FAIL ir-lines: no call site"; failed=$((failed + 1)); fi
# Plain ir: one comment line where the code of each file begins, an open procedure's text counting for
# the file that called it; a closed procedure's name on its call; a variable's name where its cell first appears.
expect ir-files 0 ir "$tmp/lines.eps" &&
    has_line ir-files "; ВводВывод.eps" && has_line ir-files "; $tmp/lines.eps" &&
    if [ "$(grep -c '^;' "$tmp/out")" = 2 ]; then passed=$((passed + 1)); else
        echo "FAIL ir-files: want 2 comment lines, got $(grep -c '^;' "$tmp/out")"; failed=$((failed + 1)); fi
if grep -q '^[0-9]* call ->[0-9]*  ; ВЫВОДСИМВОЛА$' "$tmp/out" && [ "$(grep -c '@[0-9]* x$' "$tmp/out")" = 1 ] &&
   grep -q '^[0-9]* move @[0-9]* <- #1  ; @[0-9]* x$' "$tmp/out"; then passed=$((passed + 1)); else
    echo "FAIL ir-names: $(grep 'call\| x$' "$tmp/out" | tail -4)"; failed=$((failed + 1)); fi
expect lines-only-ir 64 run --lines "$sum"

# Limits that end in a code, not in exhausted memory (docs/translator.md, "Limits").
{ printf 'начало\n'; yes 'x:=1;' | head -n 100001; printf 'стоп конец*\n'; } > "$tmp/many.eps"
expect statements-limit 1 check "$tmp/many.eps" && has statements-limit err E_STATEMENTS
{ printf 'нужно ВводВывод;\nначало список а[1×8];\n'; yes 'ВЫВОД(а,0);' | head -n 80000; printf 'стоп конец*\n'; } > "$tmp/constructs.eps"
expect constructs-limit 1 check "$tmp/constructs.eps" && has constructs-limit err E_OPEN_SIZE

# The example converter: the eleven operators become their ASCII aliases, except inside quotes.
ascii=$(dirname "$0")/../examples/ascii_operators.eps
printf 'a×b≠c∨d⊕e←f→g↑h≤i≥j∈k∉l "×" {↑ "} ≠ \047≤\047 я\n' > "$tmp/ops.txt"
if "$bin" run "$ascii" < "$tmp/ops.txt" > "$tmp/out" 2> "$tmp/err"; then
    passed=$((passed + 1)); line_is almost-ascii 1 'a*b!=c|d^e<<f>>g@h<=i>=j~k!~l "×" {@ "} != '"'≤'"' я'
else
    echo "FAIL almost-ascii: exit $?"; failed=$((failed + 1))
fi

echo "$passed passed, $failed failed"
[ "$failed" -eq 0 ]
