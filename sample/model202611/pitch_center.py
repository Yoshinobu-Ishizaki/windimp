"""Pitch centre of a partial and the pressure range that keeps it.

For each instrument of evaluate.sh (out/), partial N (default 6, f'):

1. Middle state.  At a mouth pressure P the lip frequency is swept slowly
   (blow -s/-p over 30 s; the sound runs on continuously) and the lip of the
   largest level on partial N (smoothed over 1 s) is taken.  P is chosen so that this largest
   level in the mouthpiece is LEVEL dB (default 150 dB re 20 uPa).  The
   frequency sounded there is the pitch centre, given in cents against the
   equal-tempered note (a' = 442 Hz).
2. Holding the centre.  From the middle state the mouth pressure is moved
   slowly (40 s) up to 4000 Pa, and in another run down to 200 Pa (blow -K),
   while blow -L corrects the lip frequency to keep the pitch at the centre,
   as a player listening.  The range is the pressures reached without
   leaving the centre by more than TOL cents for longer than OUT_MAX.

Lip: -A 60 -g 1, other lip options at the defaults of blow.  Writes
out/pitch_center_n<N>.csv and .png; the -L logs are out/pc_*.csv.

usage: python3 pitch_center.py [N [PAR [LEVEL]]]   PAR: s (lip frequency, default), g, Q, H
       CENTER=et (environment): always centre on the equal-tempered note
       (the middle state is always found with the lip frequency)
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
LIP = ["-A", "60", "-g", "1"]
TOL = 5.0      # cents
OUT_MAX = 0.3  # s: longer outside TOL ends the range
SETTLE = 3.0   # s at the middle pressure before the ramp
SMOOTH = 51    # log rows (20 ms each) to smooth the level of a lip sweep
RAMP = 40.0
NP = 6         # the partial (set in main)
NEAR = 50.0    # cents around the resonance where the centre is looked for
ET_ONLY = os.environ.get("CENTER", "") == "et"  # CENTER=et: always the ET note
SLOPE_MAX = 0.2  # above this the partial has no definite centre: use the ET note
RES = {}
KIND = {}
PAR = "s"      # the parameter that holds the pitch (blow -j)    # s from the middle pressure to the end of the ramp


def note_freq(n):
    return A4 * 2 ** (round(12 * math.log2(n * BB1 / A4)) / 12)


def run(args, tag):
    log = os.path.join(OUT, f"pc_n{NP}_{tag}.csv")
    subprocess.run([f"{BIN}blow", *LIP, *args, "-l", log, "-o", os.path.join(OUT, f"pc_n{NP}_{tag}.wav")],
                   capture_output=True, check=True)
    with open(log) as f:
        return [{k: float(v) for k, v in r.items()} for r in csv.DictReader(f)]


def lip_sweep(ires, inst, fnote, flip0, P):
    """the centre in a slow lip sweep: (level dB, flip, f, kind, slope)

    The pitch-centre ("tsubo") is where the pitch depends least on the lip:
    the smallest local slope d(cents played)/d(cents of the lip) within NEAR
    cents of the resonance.  If even that slope is above SLOPE_MAX, the partial
    has no definite centre and the equal-tempered note is taken instead (as a
    player tunes such notes to a' = 442 Hz)."""
    rows = run(["-P", f"{P:.1f}", "-s", f"{1.25 * flip0:.3f}", "-p", f"{0.8 * flip0:.3f}",
                "-L", f"{-fnote:.4f}", "-t", "45", ires], f"sweep_{inst}_{P:.0f}")
    res = RES[inst]
    lo, hi = math.sqrt(res[NP - 2] * res[NP - 1]), math.sqrt(res[NP - 1] * res[NP])
    on = [r for r in rows if lo < r["f"] < hi and r["t"] > 0.5]
    runs, cur = [], on[:1]
    for p, q in zip(on, on[1:]):
        if q["t"] - p["t"] > 0.05:
            runs.append(cur)
            cur = []
        cur.append(q)
    runs.append(cur)
    on = max(runs, key=len)
    if len(on) < 3 * SMOOTH:
        return None
    lf = 1200 * np.log2([r["flip"] for r in on])
    c = 1200 * np.log2([r["f"] / fnote for r in on])
    sm = np.convolve([r["prms"] for r in on], np.ones(SMOOTH) / SMOOTH, mode="same")
    h = SMOOTH // 2
    slope = np.full(len(on), np.nan)
    for i in range(h, len(on) - h):
        slope[i] = np.polyfit(lf[i - h:i + h + 1], c[i - h:i + h + 1], 1)[0]
    # search near the resonance (within NEAR cents), away from the jumps at both ends
    cres = 1200 * math.log2(res[NP - 1] / fnote)
    ok = np.zeros(len(on), bool)
    ok[SMOOTH:len(on) - SMOOTH] = True
    ok &= np.abs(c - cres) < NEAR
    if not ok.any():
        return None
    k = int(np.nanargmin(np.where(ok, np.abs(slope), np.inf)))
    kind = "flat"
    smin = abs(float(slope[k]))
    span = (float(c[0]), float(c[-1]))
    if abs(slope[k]) > SLOPE_MAX or ET_ONLY:
        kind = "ET"
        k = int(np.argmin(np.abs(c)))
    f = float(np.median([r["f"] for r in on[max(0, k - h // 2):k + h // 2 + 1]]))
    return (20 * math.log10(sm[k] / 2e-5), on[k]["flip"], f, kind,
            float(slope[k]) if not np.isnan(slope[k]) else float("nan"), smin, span)


def middle(ires, inst, fnote, flip0, level):
    """(P, flip, f, level) of the middle state; level against log P is interpolated"""
    pts = []
    P = 1250.0
    for _ in range(8):
        r = lip_sweep(ires, inst, fnote, flip0, P)
        if r is None:
            P *= 1.15
            continue
        pts.append((P, *r))
        print(f"{inst}: P {P:.0f} -> {r[0]:.1f} dB lip {r[1]:.1f} f {r[2]:.2f} {r[3]} slope {r[4]:.2f}",
              file=sys.stderr)
        if abs(r[0] - level) < 0.3:
            break
        if len(pts) >= 2:
            (P1, L1, *_), (P2, L2, *_) = sorted(pts, key=lambda x: abs(x[1] - level))[:2]
            if L1 != L2:
                P = math.exp(math.log(P1) + (level - L1) * (math.log(P2) - math.log(P1)) / (L2 - L1))
                P = min(max(P, 0.5 * P1), 2 * P1)
                continue
        P *= 10 ** ((level - r[0]) / 40)  # about 2 dB of level per dB of pressure
    best = min(pts, key=lambda x: abs(x[1] - level))
    KIND[inst] = best[4:]
    return best[0], best[2], best[3], best[1]


def hold(ires, inst, mid, P_end):
    P0, flip, fc, _ = mid
    sched = os.path.join(OUT, f"pc_sched_{inst}_{P_end:.0f}.csv")
    with open(sched, "w") as f:
        f.write(f"0,{P0:.1f}\n{SETTLE},{P0:.1f}\n{SETTLE + RAMP},{P_end:.1f}\n")
    rows = run(["-K", sched, "-P", f"{P0:.1f}", "-s", f"{flip:.3f}", "-L", f"{fc:.4f}", "-j", PAR,
                "-t", f"{SETTLE + RAMP + 0.5}", ires], f"hold_{PAR}_{inst}_{P_end:.0f}")
    reach, bad = P0, 0
    for r in rows:
        if r["t"] < SETTLE:
            continue
        if r["f"] <= 0 or abs(1200 * math.log2(r["f"] / fc)) > TOL:
            bad += 1  # a short excursion that the lip brings back is allowed
            if bad * 0.02 >= OUT_MAX:
                break
        else:
            bad = 0
            reach = r["P"]
    return reach, rows


def main():
    global NP, PAR
    n = NP = int(sys.argv[1]) if len(sys.argv) > 1 else 6
    PAR = sys.argv[2] if len(sys.argv) > 2 else "s"
    level = float(sys.argv[3]) if len(sys.argv) > 3 else 150.0
    fnote = note_freq(n)
    flip0 = None
    for line in open(os.path.join(OUT, "lip_ref.csv")):
        if line.startswith(f"# {n},"):
            flip0 = float(line.split(",")[3])
    insts = sorted(os.path.basename(p)[3:-4] for p in glob.glob(os.path.join(OUT, "ls_*.csv")))
    ires = {i: os.path.join(OUT, i + ".csv") for i in insts}
    import sweep_summary as ss
    for i in insts:
        RES[i] = ss.resonances(os.path.join(OUT, i + ".imp"))

    def one(i):
        m = middle(ires[i], i, fnote, flip0, level)
        return i, m, hold(ires[i], i, m, 4000.0), hold(ires[i], i, m, 200.0)
    with cf.ThreadPoolExecutor(len(insts)) as ex:
        res = list(ex.map(one, insts))
    stem = os.path.join(OUT, f"pitch_center_n{n}" + ("" if PAR == "s" else f"_{PAR}"))
    with open(stem + ".csv", "w", newline="") as fo:
        w = csv.writer(fo)
        w.writerow(["instrument", "P_mid", "flip_mid", "f_center", "cents_vs_ET", "level_dB",
                    "P_low", "P_high", "range_dB", f"{PAR}_at_low", f"{PAR}_at_high", "centre", "slope", "slope_min", "span_hi_c", "span_lo_c"])
        for i, (P0, fl, fc, lv), (hi, rup), (lo, rdn) in res:
            fl_hi = [r["par"] for r in rup if r["t"] >= SETTLE and r["P"] <= hi][-1]
            fl_lo = [r["par"] for r in rdn if r["t"] >= SETTLE and r["P"] >= lo][-1]
            w.writerow([i, f"{P0:.0f}", f"{fl:.2f}", f"{fc:.3f}", f"{1200 * math.log2(fc / fnote):.1f}",
                        f"{lv:.1f}", f"{lo:.0f}", f"{hi:.0f}", f"{20 * math.log10(hi / lo):.2f}",
                        f"{fl_lo:.3g}", f"{fl_hi:.3g}", KIND[i][0], f"{KIND[i][1]:.2f}", f"{KIND[i][2]:.2f}",
                        f"{KIND[i][3][0]:.0f}", f"{KIND[i][3][1]:.0f}"])
    plot(res, n, fnote, level, stem)


def plot(res, n, fnote, level, stem):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    fig, ax = plt.subplots(1, 3, figsize=(16, 4.8))
    for j, (i, (P0, fl, fc, lv), (hi, rup), (lo, rdn)) in enumerate(res):
        lab = (f"{i.replace('model202611_Bb_', '')}: centre {1200 * math.log2(fc / fnote):+.1f} c, "
               f"{lo:.0f}-{hi:.0f} Pa ({20 * math.log10(hi / lo):.1f} dB)")
        for k, rows in enumerate((rup, rdn)):
            r = [x for x in rows if x["t"] >= SETTLE and x["f"] > 0]
            P = np.array([x["P"] for x in r])
            ax[0].plot(P, [x["par"] for x in r], color=f"C{j}", lw=1, label=lab if k == 0 else None)
            ax[1].plot(P, [1200 * math.log2(x["f"] / fc) for x in r], color=f"C{j}", lw=0.8)
            ax[2].plot(P, [20 * math.log10(x["prms"] / 2e-5) for x in r], color=f"C{j}", lw=1)
        if PAR == "s":
            ax[0].plot([P0], [fl], "*", color=f"C{j}", ms=12)
        for a in ax[:2]:
            a.axvline(lo, color=f"C{j}", ls=":", lw=0.8)
            a.axvline(hi, color=f"C{j}", ls=":", lw=0.8)
    ax[1].set_ylim(-30, 30)
    ax[1].axhspan(-TOL, TOL, color="0.9")
    ax[2].axhline(level, color="0.5", lw=0.8)
    ax[0].set_ylabel("lip frequency [Hz]  (*: middle state)" if PAR == "s"
                     else {"g": "-g rest opening [mm]", "Q": "-Q", "H": "-H [mm]"}[PAR])
    ax[1].set_ylabel("cents from the centre")
    ax[2].set_ylabel("level in the mouthpiece [dB]")
    for a in ax:
        a.set_xscale("log")
        a.set_xlabel("mouth pressure [Pa]")
        a.grid(alpha=0.3, which="both")
    ax[0].legend(fontsize=8)
    fig.suptitle(f"partial {n}: centre = largest level in a lip sweep at {level:g} dB; held by -{PAR} "
                 f"alone (blow -L -j {PAR}) while the pressure moves; cents vs {fnote:.2f} Hz (a' = {A4:g})")
    plt.tight_layout()
    fig.savefig(stem + ".png", dpi=90)


if __name__ == "__main__":
    main()
