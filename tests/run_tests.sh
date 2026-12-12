#!/bin/bash
# Golden-output regression tests for windimp.
#   tests/run_tests.sh            compare against tests/expected
#   UPDATE=1 tests/run_tests.sh   (re)generate tests/expected from current binaries
# Each case runs in a scratch copy of sample/ so sample data is never modified.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${SRC:-$HERE/../src}
SAMPLE=$HERE/../sample
EXPECTED=$HERE/expected
TOL_REL=${TOL_REL:-1e-9}
TOL_ABS=${TOL_ABS:-1e-12}
if command -v uv >/dev/null 2>&1; then PY=(uv run -q python -I); else PY=(python3 -I); fi

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
pass=0; fail=0

check() { # actual expected label
    if [ ! -f "$2" ]; then echo "FAIL $3: missing expected $2"; return 1; fi
    out=$("${PY[@]}" "$HERE/compare.py" "$1" "$2" "${TOL_REL_CASE:-$TOL_REL}" "${TOL_ABS_CASE:-$TOL_ABS}") && return 0
    echo "FAIL $3"; echo "$out" | sed 's/^/     /'; return 1
}

while IFS=$'\t' read -r name cmd files rel abs; do
    case "$name" in ''|\#*) continue;; esac
    # optional per-case tolerances (columns 4 and 5) override the defaults
    TOL_REL_CASE=${rel:-$TOL_REL}; TOL_ABS_CASE=${abs:-$TOL_ABS}
    dir=$work/$name; mkdir -p "$dir"; cp "$SAMPLE"/* "$dir"/
    for f in $files; do [ "$f" = - ] || rm -f "$dir/$f"; done
    prog=${cmd%% *}; args=${cmd#"$prog"}
    (cd "$dir" && eval "\"$SRC/$prog\" $args" >"$dir/.stdout" 2>/dev/null </dev/null; echo $? >"$dir/.rc")
    if [ -n "${UPDATE:-}" ]; then
        mkdir -p "$EXPECTED/$name"
        cp "$dir/.stdout" "$EXPECTED/$name/stdout"; cp "$dir/.rc" "$EXPECTED/$name/rc"
        for f in $files; do [ "$f" = - ] || cp "$dir/$f" "$EXPECTED/$name/$f"; done
        echo "updated $name"; continue
    fi
    ok=1
    [ "$(cat "$dir/.rc")" = "$(cat "$EXPECTED/$name/rc" 2>/dev/null)" ] || { echo "FAIL $name: exit code $(cat "$dir/.rc") != $(cat "$EXPECTED/$name/rc" 2>/dev/null)"; ok=0; }
    check "$dir/.stdout" "$EXPECTED/$name/stdout" "$name (stdout)" || ok=0
    for f in $files; do
        [ "$f" = - ] && continue
        check "$dir/$f" "$EXPECTED/$name/$f" "$name ($f)" || ok=0
    done
    if [ $ok = 1 ]; then pass=$((pass+1)); else fail=$((fail+1)); fi
done <"$HERE/cases.tsv"

[ -n "${UPDATE:-}" ] && exit 0

# every command shown in the documentation must be one of the cases above
if ! "${PY[@]}" "$HERE/check_doc_examples.py"; then fail=$((fail+1)); fi

echo "passed: $pass, failed: $fail"
[ $fail = 0 ]
