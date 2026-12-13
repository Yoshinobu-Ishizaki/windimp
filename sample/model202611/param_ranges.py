"""Which blow parameters let each partial sound, and over what range.

For each partial n of the instrument, the lip starts from a base setting
(-A 60 -g 1, the other lip options at the defaults of blow, the lip
frequency where lipstab gives the lowest threshold for n, and the mouth
pressure 1.5 times that threshold).  Each parameter is then varied alone over
a grid, the sound is calculated (blow -M, 1.5 s) and it is recorded which
resonance it sounds on.  Writes out/param_ranges.csv and
out/param_ranges.png.

usage: python3 param_ranges.py [INSTRUMENT]   (default model202611_Bb_s+1.75)
       run evaluate.sh first; needs numpy and matplotlib; BIN as in evaluate.sh
"""
import concurrent.futures as cf
import csv
import os
import subprocess
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "out")
BIN = os.environ.get("BIN", "")
BIN = os.path.abspath(BIN) + "/" if BIN else ""
PARTIALS = range(2, 13)
BASE = {"A": 60.0, "g": 1.0, "H": 5.0, "D": 3.0, "W": 10.0, "n": 0.01, "Q": 10.0, "C": 20.0}
# grids: absolute for the lip options, relative for the lip frequency and the pressure
GRID = {
    "A": np.arange(0, 90.1, 7.5),
    "g": np.arange(0, 3.01, 0.25),
    "H": np.arange(1, 12.1, 1),
    "D": np.arange(0.5, 8.01, 0.5),
    "W": np.arange(4, 24.1, 2),
    "n": np.geomspace(0.002, 0.05, 12),
    "Q": np.geomspace(2, 40, 12),
    "C": np.arange(12, 28.1, 2),
    "flip": np.arange(0.6, 1.601, 0.05),
    "P": np.geomspace(0.5, 5, 14),
}
LABEL = {
    "A": "-A バネの角度 [°]", "g": "-g 静止時の開き [mm]", "H": "-H 唇の受圧高 [mm]",
    "D": "-D 唇の受圧厚 [mm]", "W": "-W 唇の受圧幅 [mm]", "n": "-n 唇の粘性 [Ns/m]",
    "Q": "-Q 唇の Q 値", "C": "-C カップ直径 [mm]",
    "flip": "-s 唇の周波数 / 基準", "P": "-P 口腔内圧 / しきい圧",
}


def base_lips(imp):
    """lip frequency and threshold per partial from lipstab"""
    r = subprocess.run([f"{BIN}lipstab", "-A", "60", "-g", "1", "-s", "60", "-p", "1100",
                        "-c", "5", "-r", "44100", imp], capture_output=True, text=True, check=True)
    lips = {}
    for line in r.stdout.splitlines():
        if line.startswith("# ") and line[2].isdigit():
            c = line[2:].split(",")
            lips[int(c[0])] = (float(c[3]), float(c[2]))  # flip, Pth
    return lips


def run(ires, n, flip, pth, name, val):
    p = dict(BASE)
    f, P = flip, 1.5 * pth
    if name == "flip":
        f = flip * val
    elif name == "P":
        P = pth * val
    else:
        p[name] = val
    args = [f"{BIN}blow", "-M", f"{P:.1f}", "-s", f"{f:.3f}", "-p", f"{f:.3f}", "-t", "1.5"]
    for k, v in p.items():
        args += [f"-{k}", f"{v:g}"]
    r = subprocess.run(args + [ires], capture_output=True, text=True, cwd=OUT)
    row = r.stdout.splitlines()[1].split(",") if r.returncode == 0 else []
    got = int(row[3]) if len(row) > 3 and row[3] else 0
    gain = float(row[6]) if len(row) > 6 and row[6] else 0.0
    return n, name, val, got, gain


def main():
    inst = sys.argv[1] if len(sys.argv) > 1 else "model202611_Bb_s+1.75"
    imp, ires = os.path.join(OUT, inst + ".imp"), os.path.join(OUT, inst + ".csv")
    lips = base_lips(imp)
    jobs = [(ires, n, *lips[n], name, float(v)) for n in PARTIALS for name, g in GRID.items() for v in g]
    with cf.ThreadPoolExecutor(os.cpu_count()) as ex:
        res = list(ex.map(lambda j: run(*j), jobs))
    with open(os.path.join(OUT, "param_ranges.csv"), "w", newline="") as fo:
        w = csv.writer(fo)
        w.writerow(["n", "param", "value", "sounds_on", "gain"])
        w.writerows(res)
    plot(res, inst)


def plot(res, inst):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    from matplotlib import font_manager
    for f in ("Noto Sans CJK JP", "IPAexGothic", "Hiragino Sans", "Yu Gothic"):
        if any(f == e.name for e in font_manager.fontManager.ttflist):
            plt.rcParams["font.family"] = f
            break
    fig, axs = plt.subplots(2, 5, figsize=(18, 8))
    for ax, name in zip(axs.flat, GRID):
        for n in PARTIALS:
            r = [x for x in res if x[0] == n and x[1] == name]
            on = [x[2] for x in r if x[3] == n]
            other = [x[2] for x in r if x[3] not in (0, n)]
            ax.plot([n] * len(other), other, "x", color="0.7", ms=4)
            ax.plot([n] * len(on), on, "o", color="C2", ms=4)
            if on:
                ax.vlines(n, min(on), max(on), color="C2", lw=2, alpha=0.5)
        if name in BASE:
            ax.axhline(BASE[name], color="C3", lw=0.8)
        else:
            ax.axhline(1.0 if name == "flip" else 1.5, color="C3", lw=0.8)
        if name in ("n", "Q", "P"):
            ax.set_yscale("log")
        ax.set_title(LABEL[name], fontsize=10)
        ax.set_xticks(list(PARTIALS))
        ax.set_xlabel("狙う倍音")
        ax.grid(alpha=0.3)
    fig.suptitle(f"{inst}: 1 つのパラメータだけを動かしたとき狙った倍音で鳴る範囲"
                 "(緑: 狙った倍音、灰 ×: 別の倍音、印なし: 鳴らない、赤線: 基準値)")
    plt.tight_layout()
    fig.savefig(os.path.join(OUT, "param_ranges.png"), dpi=90)


if __name__ == "__main__":
    main()
