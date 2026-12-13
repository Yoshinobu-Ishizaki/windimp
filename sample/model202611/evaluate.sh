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
[ -n "$BIN" ] && BIN="$BIN/"
PY=${PY:-"uv run --with numpy"}
HERE=$(cd "$(dirname "$0")" && pwd)
LIP="-A 60 -g 1"
NIRES=17500   # drop the end of the response (see docs: wrapped part of the IFFT)
mkdir -p out
cd out
[ $# -eq 0 ] && set -- -1 0 1.75 3
for s in "$@"; do
    name=$(cd "$HERE" && python3 mouthpipe_variants.py "$s")
    mv "$HERE/$name" .
    b=${name%.men}
    "${BIN}calcimp" -m 22050 "$name" > /dev/null
    "${BIN}imp2impls" "$b.imp" > "$b.csv"
    "${BIN}lipstab" $LIP -s 80 -p 800 -c 5 -r 44100 "$b.imp" > "ls_$b.csv"
    "${BIN}blow" -M 500,1000,1500,2000,3000 $LIP -s 150 -p 750 -c 10 -t 1.5 \
        -N $NIRES "$b.csv" > "map_$b.csv"
    # crescendo 100 -> 4000 Pa -> decrescendo over 8 s, lip at the lowest
    # threshold of each resonance (from lipstab)
    echo "n,P_on,P_up_leave,up_to,P_down_back,P_off,hyst,dB_lo,dB_hi,range_dB,cents_lo,cents_hi" > "sweep_$b.csv"
    grep '^# [0-9]' "ls_$b.csv" | sed 's/^# //' | while IFS=, read n fres pth flip rest; do
        [ "$n" -ge 3 ] && [ "$n" -le 11 ] || continue
        "${BIN}blow" -P 100 -R 4000 -S 2 $LIP -s "$flip" -t 8 -N $NIRES \
            -o "tri_${b}_$n.wav" "$b.csv" > /dev/null 2>&1
        $PY "$HERE/sweep_summary.py" "$b.imp" "tri_${b}_$n.wav" 100 4000 8000 "$n" >> "sweep_$b.csv"
    done
    echo "$b done" >&2
done
