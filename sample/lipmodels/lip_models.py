"""Thresholds and pitch of the lip models of docs/*/lip-models.md.

Runs lipstab on ../samplehorn.imp for three settings of the lip:

  A45    the defaults (-A 45 -g 0.5, Q = 10, n = 0.01)
  A0     outward only (-A 0 -g 0.5)
  1dof   outward only with a fixed surface density mu = 1.3 kg/m2 and Q = 5,
         as in Petiot et al. (one run per lip frequency, n = mu W H 2 pi f / Q)

and, to tell the two differences between A0 and 1dof apart,

  A0Q5   A0 with Q = 5 (windimp's mass law m = nQ / (2 pi f))
  mu10   1dof with Q = 10 (fixed surface density only)

It writes out/lip_models.csv (per resonance: Pth_min in Pa and cents_lo,
the lowest pitch at the threshold where the resonance wins),
out/lip_models.png (A45, A0, 1dof) and out/lip_models_breakdown.png
(A0, A0Q5, mu10, 1dof).

usage: python3 lip_models.py          needs matplotlib; BIN (environment)
                                      is the directory of lipstab, default PATH
"""
import collections
import csv
import math
import os
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "out")
IMP = os.path.join(HERE, "..", "samplehorn.imp")
BIN = os.environ.get("BIN", "")
LIPSTAB = os.path.join(os.path.abspath(BIN), "lipstab") if BIN else "lipstab"
SWEEP = ["-s", "50", "-p", "1200", "-c", "10", "-f", "1000"]
MU, W, H, Q1 = 1.3, 0.010, 0.005, 5.0
NS = range(3, 15)


def summary(args):
    """lipstab summary lines -> {n: (fres, Pth_min, cents_lo)}"""
    out = subprocess.run([LIPSTAB, *args, IMP], capture_output=True,
                         text=True, check=True).stdout
    res = {}
    for line in out.splitlines():
        if line.startswith("# ") and not line.startswith("# n"):
            c = line[2:].split(",")
            res[int(c[0])] = (float(c[1]), float(c[2]),
                              float(c[4]) if c[4] else None)
    return res


def one_dof(q):
    """one lipstab run per lip frequency with n for a fixed surface density"""
    rows = collections.defaultdict(list)
    for i in range(551):  # 50 .. 1199 Hz in 10 cent steps
        f = 50 * 2 ** (i / 120)
        n = MU * W * H * 2 * math.pi * f / q
        out = subprocess.run(
            [LIPSTAB, "-A", "0", "-g", "0.5", "-Q", str(q), "-n", f"{n:.6g}",
             "-P", "30000", "-s", f"{f:.6f}", "-p", f"{f:.6f}", "-f", "1000",
             IMP], capture_output=True, text=True, check=True).stdout
        for line in out.splitlines()[1:]:
            if line and not line.startswith("#"):
                _, k, fres, pth, _, cents, win = line.split(",")
                rows[int(k)].append((float(fres), float(pth), float(cents),
                                     win == "1"))
    res = {}
    for k, rs in rows.items():
        won = [r[2] for r in rs if r[3]]
        res[k] = (rs[0][0], min(r[1] for r in rs), min(won) if won else None)
    return res


def main():
    os.makedirs(OUT, exist_ok=True)
    data = {
        "A45": summary(["-P", "10000", *SWEEP]),
        "A0": summary(["-A", "0", "-P", "10000", *SWEEP]),
        "1dof": one_dof(Q1),
        "A0Q5": summary(["-A", "0", "-Q", str(Q1), "-P", "30000", *SWEEP]),
        "mu10": one_dof(10.0),
    }
    with open(os.path.join(OUT, "lip_models.csv"), "w", newline="") as fp:
        w = csv.writer(fp)
        w.writerow(["n", "fres", "model", "Pth_min", "cents_lo"])
        for name, d in data.items():
            for k in NS:
                if k in d:
                    w.writerow([k, d[k][0], name, d[k][1],
                                "" if d[k][2] is None else d[k][2]])
    plot(data, ["A45", "A0", "1dof"], "lip_models.png")
    plot(data, ["A0", "A0Q5", "mu10", "1dof"], "lip_models_breakdown.png")


STYLE = {  # categorical slots of the docs palette, one per setting
    "A45": ("#257de0", "o", "-A 45 (default)"),
    "A0": ("#f47230", "s", "-A 0: Q = 10, m ∝ 1/f"),
    "1dof": ("#00a383", "^", "Petiot-like: μ = 1.3 kg/m², Q = 5"),
    "A0Q5": ("#6a4ce2", "D", "-A 0 with Q = 5 only"),
    "mu10": ("#8a5a00", "v", "-A 0 with μ = 1.3 kg/m² only"),
}


def plot(data, names, fname):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(7, 7), sharex=True,
                                   constrained_layout=True)
    for name in names:
        d = data[name]
        col, mk, label = STYLE[name]
        ks = [k for k in NS if k in d]
        ax1.plot(ks, [d[k][1] for k in ks], color=col, marker=mk, ms=6,
                 lw=2, label=label)
        # a resonance that never wins has no pitch: leave a gap in the line
        ax2.plot(ks, [math.nan if d[k][2] is None else d[k][2] for k in ks],
                 color=col, marker=mk, ms=6, lw=2, label=label)
    ax1.set_yscale("log")
    ax1.set_ylabel("threshold pressure Pth (Pa)")
    ax1.set_title("Threshold of each resonance (lowest over the lip frequency)",
                  loc="left", fontsize=11)
    ax2.set_ylabel("pitch at threshold (cents from resonance)")
    ax2.set_xlabel("resonance n of samplehorn.imp")
    ax2.set_title("Pitch at the threshold (cents_lo)", loc="left", fontsize=11)
    ax2.axhline(0, color="#9c9c9c", lw=1)
    ax2.set_xticks(list(NS))
    for ax in (ax1, ax2):
        ax.grid(True, color="#e6e6e6", lw=0.8)
        ax.set_axisbelow(True)
        for s in ("top", "right"):
            ax.spines[s].set_visible(False)
    ax1.legend(frameon=False, fontsize=9)
    fig.savefig(os.path.join(OUT, fname), dpi=90)
    plt.close(fig)


if __name__ == "__main__":
    main()
