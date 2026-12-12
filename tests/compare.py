"""Compare two text files, treating numbers as equal within a tolerance.

usage: compare.py ACTUAL EXPECTED [REL_TOL] [ABS_TOL]
Non-numeric text must match exactly; numeric fields (separated by commas,
spaces or tabs) must agree within rel_tol/abs_tol.
"""
import math
import re
import sys

SPLIT = re.compile(r"([,\s]+)")


def tokens(line):
    return SPLIT.split(line.rstrip("\r\n"))


def same(a, b, rel, absol):
    if a == b:
        return True
    try:
        x, y = float(a), float(b)
    except ValueError:
        return False
    if math.isnan(x) and math.isnan(y):
        return True
    return math.isclose(x, y, rel_tol=rel, abs_tol=absol)


def main(argv):
    actual, expected = argv[1], argv[2]
    rel = float(argv[3]) if len(argv) > 3 else 1e-9
    absol = float(argv[4]) if len(argv) > 4 else 1e-12
    with open(actual, encoding="utf-8", errors="replace") as fa, \
         open(expected, encoding="utf-8", errors="replace") as fe:
        la, le = fa.readlines(), fe.readlines()
    for n, (a, e) in enumerate(zip(la, le), 1):
        ta, te = tokens(a), tokens(e)
        if len(ta) != len(te) or not all(same(p, q, rel, absol) for p, q in zip(ta, te)):
            if len(la) != len(le):
                print(f"line count differs: {len(la)} vs {len(le)}")
            print(f"line {n} differs:\n  actual:   {a.rstrip()}\n  expected: {e.rstrip()}")
            return 1
    if len(la) != len(le):
        n = min(len(la), len(le))
        extra = (la if len(la) > len(le) else le)[n].rstrip()
        side = "actual" if len(la) > len(le) else "expected"
        print(f"line count differs: {len(la)} vs {len(le)}; first extra line ({side}, {n + 1}): {extra}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
