"""Write the expected output of src/specfun_test from mpmath reference values.

usage: uv run --with mpmath python -I tests/gen_specfun_ref.py tests/expected/specfun_test
The test case compares with an absolute tolerance of 2e-9 (the error of H_1 is
8.7e-12 with an 80-bit long double, 1.1e-9 without), so this checks the
accuracy of wi_struve_h1() and wi_bessel_j1() against an independent library
(UPDATE=1 tests/run_tests.sh would overwrite it with the program's own output:
run this script again afterwards).
"""
import os
import sys

import mpmath

mpmath.mp.dps = 40
XS = [0.001, 0.1, 0.5, 1.0, 2.0, 5.0, 10.0, 15.0, 19.9, 20.1,
      21.9, 22.1, 25.0, 30.0, 50.0, 100.0, 200.0]


def main(outdir):
    os.makedirs(outdir, exist_ok=True)
    lines = ["%g,%.15e,%.15e" % (x, float(mpmath.struveh(1, x)), float(mpmath.besselj(1, x)))
             for x in XS]
    lines.append("powi,%.15e,%.15e" % (1.5 ** 7, (-2.0) ** -3))
    with open(os.path.join(outdir, "stdout"), "w") as f:
        f.write("\n".join(lines) + "\n")
    with open(os.path.join(outdir, "rc"), "w") as f:
        f.write("0\n")


if __name__ == "__main__":
    main(sys.argv[1])
