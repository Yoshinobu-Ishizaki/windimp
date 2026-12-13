"""Summarise a crescendo-decrescendo made by blow -R.

The mouth pressure goes linearly from P0 up to P1 in the first half and back
to P0 in the second half.  In 40 ms windows (hop 20 ms) the pitch is found by
the normalised autocorrelation and assigned to the nearest resonance of the
impedance file.  For the target resonance n it prints one CSV line:

  n,P_on,P_up_leave,up_to,P_down_back,P_off,hyst,dB_lo,dB_hi,range_dB,cents_lo,cents_hi

  P_on        first pressure (rising) where n sounds steadily
  P_up_leave  rising: where the sound leaves n (another resonance or silence)
  up_to       the resonance it goes to (0: silence, '' when it never leaves)
  P_down_back falling: where n comes back (empty when it was never left)
  P_off       falling: the lowest pressure where n still sounds
  hyst        P_on - P_off: how far below its onset the note is held
  dB_lo/hi    lowest and highest rms level of n (dB re 20 uPa) and the range
  cents_lo/hi pitch range of n (cents from the resonance)

usage: sweep_summary.py IMP WAV P0 P1 FULLSCALE_Pa N [windows.csv]
(FULLSCALE_Pa: the pressure of the full 16-bit scale, max(P0,P1) times blow -S)
"""
import math
import sys
import wave

import numpy as np


def resonances(imp):
    d = np.loadtxt(imp, delimiter=",", skiprows=1)
    f, mag = d[:, 0], np.hypot(d[:, 1], d[:, 2])
    w = max(1, int(round(20 / (f[1] - f[0]))))
    return [f[i] for i in range(1, len(f) - 1)
            if 20 < f[i] < 2000 and mag[i] == mag[max(0, i - w):i + w + 1].max()]


def windows(imp, wav, P0, P1, FS):
    """Rows (t, P, n, cents, prms) for 40 ms windows of a blow -R sound."""
    res = resonances(imp)
    with wave.open(wav) as w:
        sr = w.getframerate()
        x = np.frombuffer(w.readframes(w.getnframes()), dtype="<i2").astype(float)
    x *= FS / 32767
    T = len(x) / sr
    N, H = int(0.04 * sr), int(0.02 * sr)
    lo, hi = int(sr / 1500), int(sr / 60)
    rows = []
    for s in range(0, len(x) - N, H):
        t = (s + N / 2) / sr
        P = P0 + (P1 - P0) * t / (T / 2) if t < T / 2 else P1 + (P0 - P1) * (t - T / 2) / (T / 2)
        seg = x[s:s + N] - x[s:s + N].mean()
        rms = seg.std()
        n, c = 0, None
        if t > 0.25 and rms > 1e-3 * P and rms > 0.02:
            ac = np.correlate(seg, seg, "full")[N - 1:]
            ac /= ac[0]
            r = ac[lo:hi]
            k = int(np.argmax(r))
            pk = [i for i in range(1, len(r) - 1)
                  if r[i] >= r[i - 1] and r[i] >= r[i + 1] and r[i] > 0.9 * r[k]]
            if pk and r[k] > 0.8:
                i = pk[0]
                y0, y1, y2 = r[i - 1], r[i], r[i + 1]
                den = y0 - 2 * y1 + y2
                f0 = sr / (lo + i + (0.5 * (y0 - y2) / den if den else 0))
                cs = [1200 * math.log2(f0 / fr) for fr in res]
                j = int(np.argmin(np.abs(cs)))
                n, c = j + 1, cs[j]
        rows.append((t, P, n, c, rms))
    return rows, T


def main(a):
    imp, wav = a[0], a[1]
    P0, P1, FS = float(a[2]), float(a[3]), float(a[4])
    target = int(a[5])
    rows, T = windows(imp, wav, P0, P1, FS)
    # a state counts when it lasts 3 windows (60 ms)
    st = [r[2] for r in rows]
    stable = [all(st[i + k] == st[i] for k in range(3)) if i + 2 < len(st) else False
              for i in range(len(st))]
    half = T / 2
    up = [i for i, r in enumerate(rows) if r[0] < half]
    dn = [i for i, r in enumerate(rows) if r[0] >= half]
    P_on = P_leave = up_to = P_back = P_off = None
    on = False
    for i in up:
        if not on and st[i] == target and stable[i]:
            on, P_on = True, rows[i][1]
        elif on and st[i] != target and stable[i]:
            P_leave, up_to = rows[i][1], st[i]
            break
    left = P_leave is not None
    for i in dn:
        if st[i] == target and stable[i]:
            if left and P_back is None:
                P_back = rows[i][1]
            P_off = rows[i][1]
    lv = [20 * math.log10(r[4] / 2e-5) for i, r in enumerate(rows) if r[2] == target and stable[i]]
    cs = [r[3] for i, r in enumerate(rows) if r[2] == target and stable[i]]

    def fmt(v, f="{:.0f}"):
        return "" if v is None else f.format(v)
    hyst = P_on - P_off if P_on is not None and P_off is not None else None
    print(",".join([str(target), fmt(P_on), fmt(P_leave), "" if up_to is None else str(up_to),
                    fmt(P_back), fmt(P_off), fmt(hyst),
                    fmt(min(lv) if lv else None, "{:.1f}"), fmt(max(lv) if lv else None, "{:.1f}"),
                    fmt(max(lv) - min(lv) if lv else None, "{:.1f}"),
                    fmt(min(cs) if cs else None, "{:.1f}"), fmt(max(cs) if cs else None, "{:.1f}")]))
    if len(a) > 6:
        with open(a[6], "w") as fo:
            fo.write("t,P,n,cents,prms\n")
            for t, P, n, c, rms in rows:
                fo.write(f"{t:.3f},{P:.1f},{n},{'' if c is None else f'{c:.1f}'},{rms:.3f}\n")


if __name__ == "__main__":
    main(sys.argv[1:])
