"""Playable pressure range of each partial, and its pitch against pressure.

For every instrument of evaluate.sh (out/) and every partial n = 3..11, with
the lip fixed (-A 60 -g 1, the lip frequency of out/lip_ref.csv, the same for
all instruments):

  P_low   the lowest mouth pressure at which n sounds: the lipstab threshold
          at that lip frequency (a decrescendo ends there when it is slow
          enough; this lip model has no hysteresis on a partial)
  P_high  where a slow crescendo (blow -R, 100 -> 4000 Pa in 32 s) leaves n
  range   20 log10(P_high / P_low) in dB

The pitch is given in cents from the equal-tempered note nearest to the n-th
harmonic of Bb (a' = 442 Hz; the 6th is f', 350.81 Hz).  Writes
out/playable.csv and out/playable.png (ranges and the pitch of the chosen
partial against pressure).

LIP (environment) sets other lip options (default "-A 60 -g 1"); then
out/lip_ref<TAG>.csv must be made with lipstab and those options.

usage: python3 playable.py [N_FOR_PITCH_PLOT]   (default 6)
       run evaluate.sh first; needs numpy and matplotlib; BIN as in evaluate.sh
"""
import concurrent.futures as cf
import csv
import glob
import math
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "out")
sys.path.insert(0, HERE)
import sweep_summary as ss  # noqa: E402

BIN = os.environ.get("BIN", "")
BIN = os.path.abspath(BIN) + "/" if BIN else ""
A4 = 442.0
BB1 = A4 * 2 ** (-35 / 12)  # Bb1, the fundamental of the Bb horn
NAMES = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"]
LIP = os.environ.get("LIP", "-A 60 -g 1").split()
RAMP_T = float(os.environ.get("RAMP_T", "64"))  # whole -R sweep; the rise takes half
LTAG = "" if LIP == ["-A", "60", "-g", "1"] else "_" + "".join(LIP).replace("-", "")
TAG = LTAG + ("" if RAMP_T == 64.0 else f"_t{RAMP_T:g}")
P_TOP = 4000.0


def note(n):
    """nearest equal-tempered note to the n-th harmonic: (name, frequency)"""
    k = round(12 * math.log2(n * BB1 / A4))
    f = A4 * 2 ** (k / 12)
    midi = 69 + k
    return f"{NAMES[midi % 12]}{midi // 12 - 1}", f


def lip_ref():
    lips = {}
    for line in open(os.path.join(OUT, f"lip_ref{LTAG}.csv")):
        if line.startswith("# ") and line[2].isdigit():
            c = line[2:].split(",")
            lips[int(c[0])] = float(c[3])
    return lips


def pth_at(inst, n, flip):
    """lipstab threshold of partial n at the lip frequency flip"""
    r = subprocess.run([f"{BIN}lipstab", *LIP, "-s", f"{flip}", "-p", f"{flip}",
                        "-r", "44100", "-P", "20000", os.path.join(OUT, inst + ".imp")],
                       capture_output=True, text=True, check=True)
    for line in r.stdout.splitlines()[1:]:
        c = line.split(",")
        if len(c) > 3 and not line.startswith("#") and c[1] == str(n):
            return float(c[3])
    return None


def crescendo(inst, n, flip):
    wav = os.path.join(OUT, f"cresc{TAG}_{inst}_{n}.wav")
    subprocess.run([f"{BIN}blow", "-P", "100", "-R", f"{P_TOP}", "-S", "2", *LIP,
                    "-s", f"{flip}", "-t", f"{RAMP_T}", "-o", wav, os.path.join(OUT, inst + ".csv")],
                   capture_output=True, check=True)
    rows, T = ss.windows(os.path.join(OUT, inst + ".imp"), wav, 100, P_TOP, 2 * P_TOP)
    res = ss.resonances(os.path.join(OUT, inst + ".imp"))[n - 1]
    st = [r[2] for r in rows]
    ok = [i + 2 < len(st) and st[i] == st[i + 1] == st[i + 2] for i in range(len(st))]
    up, high, on = [], None, False
    for i, r in enumerate(rows):
        if r[0] >= T / 2:
            break
        if ok[i] and st[i] == n:
            on = True
            up.append((r[1], res * 2 ** (r[3] / 1200), r[4]))
        elif on and ok[i] and st[i] != n:
            high = r[1]
            break
    return high, up


def job(inst, n, flip):
    return inst, n, flip, pth_at(inst, n, flip), *crescendo(inst, n, flip)


def main():
    pn = int(sys.argv[1]) if len(sys.argv) > 1 else 6
    lips = lip_ref()
    insts = sorted(os.path.basename(p)[3:-4] for p in glob.glob(os.path.join(OUT, "ls_*.csv")))
    jobs = [(i, n, lips[n]) for i in insts for n in range(3, 12)]
    with cf.ThreadPoolExecutor(os.cpu_count()) as ex:
        res = list(ex.map(lambda j: job(*j), jobs))
    with open(os.path.join(OUT, f"playable{TAG}.csv"), "w", newline="") as fo:
        w = csv.writer(fo)
        w.writerow(["instrument", "n", "note", "flip", "P_low", "P_high", "range_dB"])
        for inst, n, flip, lo, hi, up in res:
            rng = 20 * math.log10(hi / lo) if lo and hi else None
            w.writerow([inst, n, note(n)[0], f"{flip:.3f}", f"{lo:.0f}" if lo else "",
                        f"{hi:.0f}" if hi else "", f"{rng:.2f}" if rng else ""])
    plot(res, insts, pn)


def plot(res, insts, pn):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    fig, ax = plt.subplots(1, 2, figsize=(15, 5.5))
    k = len(insts)
    for j, inst in enumerate(insts):
        lab = inst.replace("model202611_Bb_", "")
        for _, n, _, lo, hi, up in [r for r in res if r[0] == inst]:
            if lo and hi:
                x = n + (j - (k - 1) / 2) * 0.15
                ax[0].vlines(x, lo, hi, color=f"C{j}", lw=4, label=lab if n == 3 else None)
        r = [r for r in res if r[0] == inst and r[1] == pn][0]
        lo, up = r[3], r[5]
        name, fn = note(pn)
        ax[1].plot([u[0] for u in up], [1200 * math.log2(u[1] / fn) for u in up], color=f"C{j}", label=lab)
        if lo:
            ax[1].axvline(lo, color=f"C{j}", ls=":", lw=0.8)
    ax[0].set_yscale("log")
    ax[0].set_xticks(range(3, 12))
    ax[0].set_xticklabels([f"{n}\n{note(n)[0]}" for n in range(3, 12)])
    ax[0].set_xlabel("partial")
    ax[0].set_ylabel("mouth pressure [Pa]")
    ax[0].set_title("playable range: lipstab threshold .. jump in a slow crescendo")
    ax[0].legend()
    name, fn = note(pn)
    ax[1].set_xlabel("mouth pressure [Pa]")
    ax[1].set_ylabel(f"cents from {name} = {fn:.2f} Hz (a' = {A4:g})")
    ax[1].set_title(f"partial {pn}: pitch in a slow crescendo (dotted: threshold)")
    ax[1].legend()
    for a in ax:
        a.grid(alpha=0.3)
    plt.tight_layout()
    fig.savefig(os.path.join(OUT, f"playable{TAG}.png"), dpi=90)


if __name__ == "__main__":
    main()
