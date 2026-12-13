"""Write model202611_Bb with other mouthpipe shapes.

The mouthpipe of model202611 (rows labelled "mouthpipe") is a log-type taper
from the mouthpiece exit: D(x) = d0 + (d1 - d0) ln(1 + (e^s - 1) x/L) / s,
d0 = 7.5, d1 = 12, L = 450 mm, then 12 mm.  s = 1.75 is the original
(s = 0: straight taper, s > 0: bulging, s < 0: hollow).  Only the diameters
are changed; the lengths, and so the total length, stay the same.

usage: python3 mouthpipe_variants.py S [S ...]   -> model202611_Bb_s<S>.men
"""
import math
import sys

D0, D1, L = 7.5, 12.0, 450.0
SRC = "model202611_Bb.men"


def bore(x, s):
    if x >= L:
        return D1
    u = x / L
    f = u if abs(s) < 1e-12 else math.log1p(math.expm1(s) * u) / s
    return D0 + (D1 - D0) * f


def variant(s):
    with open(SRC) as f:
        lines = f.read().splitlines()
    out, x = [lines[0] + f" mouthpipe s={s:g}"], 0.0
    for line in lines[1:]:
        cols = line.split(",")
        if len(cols) >= 4 and cols[3] == "mouthpipe":
            ln = float(cols[2])
            cols[0] = f"{bore(x, s):.6f}"
            cols[1] = f"{bore(x + ln, s):.6f}"
            x += ln
        out.append(",".join(cols))
    name = f"model202611_Bb_s{s:+.2f}.men"
    with open(name, "w") as f:
        f.write("\n".join(out) + "\n")
    return name


if __name__ == "__main__":
    for a in sys.argv[1:]:
        print(variant(float(a)))
