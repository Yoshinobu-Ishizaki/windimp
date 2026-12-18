"""Compare the instruments by the two measures kept for evaluation, per partial.

  playable range  20 log10(P_high / P_low) of out/playable.csv (playable.py)
  gain            the largest prms/P of each partial at P = 2000 Pa, from the
                  '# ' summary lines of out/map_*.csv (evaluate.sh, blow -M)

Top: the values; bottom: the difference from the original model (s = 1.75),
in dB for the range and in % for the gain.  The 3rd partial is left out (its
lip frequency does not suit it, 3.0 of docs/ja/evaluation.md).
Writes out/summary.png.

usage: python3 summary_plot.py      (run evaluate.sh and playable.py first)
"""
import csv
import glob
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "out")
REF = "s+1.75"
P_GAIN = 2000
NOISE_DB = 0.2  # spread of the range when the sweep time changes a little


def label(inst):
    return inst.replace("model202611_Bb_", "")


def playable():
    """{inst: {n: range_dB}} and {n: note}"""
    rng, notes = {}, {}
    with open(os.path.join(OUT, "playable.csv")) as f:
        for r in csv.DictReader(f):
            n = int(r["n"])
            notes[n] = r["note"]
            if r["range_dB"] and n >= 4:
                rng.setdefault(label(r["instrument"]), {})[n] = float(r["range_dB"])
    return rng, notes


def gain():
    """{inst: {n: gain_max at P_GAIN}}"""
    g = {}
    for p in glob.glob(os.path.join(OUT, "map_*.csv")):
        inst = label(os.path.basename(p)[4:-4])
        for line in open(p):
            c = line[2:].split(",")
            if line.startswith("# ") and c[0] == str(P_GAIN) and int(c[1]) >= 4:
                g.setdefault(inst, {})[int(c[1])] = float(c[8])
    return g


def skey(s):
    return float(s[1:])


def main():
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    rng, notes = playable()
    g = gain()
    insts = sorted(rng, key=skey)
    fig, ax = plt.subplots(2, 2, figsize=(12, 7), sharex=True, height_ratios=[3, 2])
    for j, inst in enumerate(insts):
        st = dict(color=f"C{j}", marker="o", label=inst.replace("s", "s = "))
        if inst == REF:
            st.update(lw=2.5)
        ns = sorted(rng[inst])
        ax[0, 0].plot(ns, [rng[inst][n] for n in ns], **st)
        ax[1, 0].plot(ns, [rng[inst][n] - rng[REF][n] for n in ns if n in rng[REF]], **st)
        ns = sorted(g[inst])
        ax[0, 1].plot(ns, [g[inst][n] for n in ns], **st)
        ax[1, 1].plot(ns, [100 * (g[inst][n] / g[REF][n] - 1) for n in ns if n in g[REF]], **st)
    band = ax[1, 0].axhspan(-NOISE_DB, NOISE_DB, color="0.85", zorder=0, label=f"±{NOISE_DB} dB (noise)")
    ax[0, 0].set_title("playable range 20 log10(P_high / P_low) [dB]")
    ax[0, 1].set_title(f"gain = prms / P at {P_GAIN} Pa (largest over the lip frequency)")
    ax[1, 0].set_ylabel(f"difference from {REF} [dB]")
    ax[1, 1].set_ylabel(f"difference from {REF} [%]")
    ax[0, 0].set_ylabel("[dB]")
    ax[0, 1].set_ylabel("prms / P")
    ns = sorted(n for n in notes if n >= 4)
    for a in ax.flat:
        a.grid(alpha=0.3)
    for a in ax[1]:
        a.axhline(0, color="k", lw=0.6)
        a.set_xticks(ns)
        a.set_xticklabels([f"{n}\n{notes[n]}" for n in ns])
        a.set_xlabel("partial")
    ax[0, 0].legend()
    ax[1, 0].legend(handles=[band], loc="upper center", fontsize=8)
    plt.tight_layout()
    fig.savefig(os.path.join(OUT, "summary.png"), dpi=90)


if __name__ == "__main__":
    main()
