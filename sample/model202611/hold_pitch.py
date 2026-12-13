"""How far the mouth pressure can change while one parameter holds the pitch.

For each instrument of evaluate.sh (out/) the target is partial N at its
equal-tempered note (a' = 442 Hz; N = 6 is f' = 350.82 Hz).  The lip is
-A 60 -g 1 with the other lip options at the defaults of blow.  For every
mouth pressure of a grid, one parameter (PARAM, default the lip frequency)
is searched so that the sound is steady on partial N at 0 cents (within
TOL cents); the pressures where this is possible form the range in which the
note can be played in tune by adjusting that parameter alone.  Each point is
a sound of 1.5 s started from rest at that pressure (blow -M).

Writes out/hold_<PARAM>_n<N>.csv and .png: the value of the parameter, the
level of the sound (dB re 20 uPa, in the mouthpiece) and the gain against
the mouth pressure.

usage: python3 hold_pitch.py [PARAM [N]]    PARAM: s (lip frequency), g, Q, H, A, W, n
       run evaluate.sh first; needs numpy and matplotlib; BIN as in evaluate.sh
"""
import concurrent.futures as cf
import csv
import glob
import math
import os
import subprocess
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "out")
BIN = os.environ.get("BIN", "")
BIN = os.path.abspath(BIN) + "/" if BIN else ""
A4 = 442.0
BB1 = A4 * 2 ** (-35 / 12)
BASE = {"A": 60.0, "g": 1.0, "H": 5.0, "D": 3.0, "W": 10.0, "n": 0.01, "Q": 10.0, "C": 20.0}
# search interval of each parameter (for s: times the lip frequency of lip_ref.csv)
RANGE = {"s": (0.7, 1.5), "g": (0.0, 3.0), "Q": (3.0, 30.0), "H": (1.0, 12.0),
         "A": (30.0, 85.0), "W": (4.0, 20.0), "n": (0.004, 0.03)}
PRESSURES = np.geomspace(400, 4000, 25)
TOL = 2.0  # cents


def note_freq(n):
    k = round(12 * math.log2(n * BB1 / A4))
    return A4 * 2 ** (k / 12)


def sound(ires, P, flip, p):
    args = [f"{BIN}blow", "-M", f"{P:.1f}", "-s", f"{flip:.4f}", "-p", f"{flip:.4f}", "-t", "1.5"]
    for k, v in p.items():
        args += [f"-{k}", f"{v:.6g}"]
    r = subprocess.run(args + [ires], capture_output=True, text=True, cwd=OUT)
    c = r.stdout.splitlines()[1].split(",") if r.returncode == 0 else []
    if len(c) < 7 or not c[3]:
        return None
    return int(c[3]), float(c[2]), float(c[5])  # partial, frequency, prms


def hold(ires, n, fnote, flip0, param, P):
    """value of param giving partial n at fnote (within TOL), or None"""
    lo, hi = RANGE[param]
    if param == "s":
        lo, hi = lo * flip0, hi * flip0

    def cents(v):
        p, f = dict(BASE), flip0
        if param == "s":
            f = v
        else:
            p[param] = v
        r = sound(ires, P, f, p)
        if r is None or r[0] != n:
            return None, r
        return 1200 * math.log2(r[1] / fnote), r
    grid = np.linspace(lo, hi, 33)
    vals = [cents(v) for v in grid]
    # a bracket of sign change between neighbours that both sound on n
    for (v0, (c0, _)), (v1, (c1, _)) in zip(zip(grid, vals), zip(grid[1:], vals[1:])):
        if c0 is None or c1 is None or (c0 > 0) == (c1 > 0):
            continue
        for _ in range(20):
            vm = 0.5 * (v0 + v1)
            cm, rm = cents(vm)
            if cm is None:
                break
            if abs(cm) <= TOL:
                return vm, cm, rm
            if (cm > 0) == (c0 > 0):
                v0, c0 = vm, cm
            else:
                v1, c1 = vm, cm
    for v, (c, r) in zip(grid, vals):  # a grid point already close enough
        if c is not None and abs(c) <= TOL:
            return v, c, r
    return None


def main():
    param = sys.argv[1] if len(sys.argv) > 1 else "s"
    n = int(sys.argv[2]) if len(sys.argv) > 2 else 6
    fnote = note_freq(n)
    flip0 = None
    for line in open(os.path.join(OUT, "lip_ref.csv")):
        if line.startswith(f"# {n},"):
            flip0 = float(line.split(",")[3])
    insts = sorted(os.path.basename(p)[3:-4] for p in glob.glob(os.path.join(OUT, "ls_*.csv")))
    jobs = [(i, P) for i in insts for P in PRESSURES]

    def job(j):
        inst, P = j
        return inst, P, hold(os.path.join(OUT, inst + ".csv"), n, fnote, flip0, param, P)
    with cf.ThreadPoolExecutor(os.cpu_count()) as ex:
        res = list(ex.map(job, jobs))
    stem = os.path.join(OUT, f"hold_{param}_n{n}")
    with open(stem + ".csv", "w", newline="") as fo:
        w = csv.writer(fo)
        w.writerow(["instrument", "P", param, "cents", "prms", "level_dB", "gain"])
        for inst, P, h in res:
            if h:
                v, c, r = h
                w.writerow([inst, f"{P:.0f}", f"{v:.5g}", f"{c:.2f}", f"{r[2]:.1f}",
                            f"{20 * math.log10(r[2] / 2e-5):.1f}", f"{r[2] / P:.4f}"])
            else:
                w.writerow([inst, f"{P:.0f}", "", "", "", "", ""])
    plot(res, insts, param, n, fnote, stem)


def plot(res, insts, param, n, fnote, stem):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    fig, ax = plt.subplots(1, 3, figsize=(16, 4.8))
    for j, inst in enumerate(insts):
        r = [(P, h) for i, P, h in res if i == inst and h]
        lab = inst.replace("model202611_Bb_", "")
        if r:
            lab += f"  {r[0][0]:.0f}-{r[-1][0]:.0f} Pa"
        P = [x[0] for x in r]
        ax[0].plot(P, [x[1][0] for x in r], "o-", color=f"C{j}", ms=3, label=lab)
        ax[1].plot(P, [20 * math.log10(x[1][2][2] / 2e-5) for x in r], "o-", color=f"C{j}", ms=3)
        ax[2].plot(P, [x[1][2][2] / x[0] for x in r], "o-", color=f"C{j}", ms=3)
    ax[0].set_ylabel({"s": "lip frequency [Hz]"}.get(param, f"-{param}"))
    ax[1].set_ylabel("level in the mouthpiece [dB]")
    ax[2].set_ylabel("gain prms/P")
    for a in ax:
        a.set_xscale("log")
        a.set_xlabel("mouth pressure [Pa]")
        a.grid(alpha=0.3, which="both")
    ax[0].legend(fontsize=8)
    fig.suptitle(f"partial {n} held at {fnote:.2f} Hz (0 cents, a' = {A4:g}) by -{param} alone")
    plt.tight_layout()
    fig.savefig(stem + ".png", dpi=90)


if __name__ == "__main__":
    main()
