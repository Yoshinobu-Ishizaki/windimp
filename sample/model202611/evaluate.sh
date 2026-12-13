#!/bin/sh
# Evaluate how model202611 (Bb, right hand in the bell) and its mouthpipe
# variants speak, with lipstab, blow -M and blow -R.  Results go to ./out.
#
#   sh evaluate.sh [s ...]          default: -1 0 1.75 3
#
# Needs calcimp, imp2impls, lipstab and blow in PATH (or BIN=.../src) and,
# for the sweep summaries, Python with numpy (uv run --with numpy, or
# PY="python3" when numpy is installed).
# Lip: -A 60 -g 1 (the other lip options at their defaults).  About 2-3
# minutes per instrument.
set -e
BIN=${BIN:-}
[ -n "$BIN" ] && BIN="$(cd "$BIN" && pwd)/"
PY=${PY:-"uv run --with numpy"}
HERE=$(cd "$(dirname "$0")" && pwd)
LIP="-A 60 -g 1"
mkdir -p out
cd out
[ $# -eq 0 ] && set -- -1 0 1.75 3
# the lip frequency of each partial is the same for all instruments: where
# lipstab gives the lowest threshold for the reference s (REF_S, default
# 1.75, the original model), so that only the bore differs
REF_S=${REF_S:-1.75}
ref=$(cd "$HERE" && python3 mouthpipe_variants.py "$REF_S")
mv "$HERE/$ref" .
"${BIN}calcimp" -m 22050 "$ref" > /dev/null
"${BIN}lipstab" $LIP -s 80 -p 1000 -c 5 -r 44100 "${ref%.men}.imp" > lip_ref.csv
for s in "$@"; do
    name=$(cd "$HERE" && python3 mouthpipe_variants.py "$s")
    mv "$HERE/$name" .
    b=${name%.men}
    "${BIN}calcimp" -m 22050 "$name" > /dev/null
    "${BIN}imp2impls" "$b.imp" > "$b.csv"
    "${BIN}lipstab" $LIP -s 80 -p 1000 -c 5 -r 44100 "$b.imp" > "ls_$b.csv"
    "${BIN}blow" -M 500,1000,1500,2000,3000 $LIP -s 150 -p 750 -c 10 -t 1.5 "$b.csv" > "map_$b.csv"
    # crescendo 100 -> 4000 Pa -> decrescendo over 8 s, lip of lip_ref.csv
    echo "n,P_on,P_up_leave,up_to,P_down_back,P_off,hyst,dB_lo,dB_hi,range_dB,cents_lo,cents_hi" > "sweep_$b.csv"
    grep '^# [0-9]' lip_ref.csv | sed 's/^# //' | while IFS=, read n fres pth flip rest; do
        [ "$n" -ge 3 ] && [ "$n" -le 11 ] || continue
        "${BIN}blow" -P 100 -R 4000 -S 2 $LIP -s "$flip" -t 8 \
            -o "tri_${b}_$n.wav" "$b.csv" > /dev/null 2>&1
        $PY "$HERE/sweep_summary.py" "$b.imp" "tri_${b}_$n.wav" 100 4000 8000 "$n" >> "sweep_$b.csv"
    done
    echo "$b done" >&2
done
