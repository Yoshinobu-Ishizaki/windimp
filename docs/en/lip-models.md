# Lip models: windimp and the one-degree-of-freedom outward lip

How the lip model of `blow` and `lipstab` relates to the one-degree-of-freedom
(1-DOF) outward-striking lip used in the literature, how to set windimp close
to it, and what `lipstab` gives with each setting.  The Japanese page
[唇モデルの比較](../ja/lip-models.md) has the same content.

## 1. The two models

| | windimp (`blow`, `lipstab`) | 1-DOF outward lip (e.g. Petiot et al.) |
|---|---|---|
| motion | front-back $x$ (outward, $+W H (P-p)$) and vertical $y$ (shutter, $-W D (P-p)$), common mass, springs $k\cos A$ and $k\sin A$ | opening $h$ only: $\ddot h + \frac{\omega_l}{Q_l}\dot h + \omega_l^2 (h-h_0) = (P_m - p)/\mu_l$ |
| rest opening | `-g`, split by the angle: $g\cos A$ front-back, $g\sin A$ vertical | $h_0$ |
| mass and stiffness | $m = nQ/(2\pi f_s)$, $k = nQ\,2\pi f_s$ ($n$, $Q$ fixed, so $m \propto 1/f_s$, $k \propto f_s$) | surface density $\mu_l$ fixed ($k \propto f_l^2$) |
| flow | $u = W\sqrt{x^2+y^2}\sqrt{2\lvert P-p\rvert/\rho}$ (divided by the cup area, as the impedance is) | $u = b\,h\sqrt{2(P_m-p)/\rho}$, $u = 0$ for $h < 0$ |
| resonator | impulse response from `calcimp` + `imp2impls` | measured input impedance (modal fit) |
| threshold | `lipstab`: linearized loop gain $Z Y / C_s = 1$, per resonance, over a sweep of the lip frequency | linear stability analysis per regime (Velut et al.) |

With `-A 0` the vertical spring vanishes and windimp's lip is the 1-DOF
outward lip with $h_0 = g$: `lipstab` drops the vertical motion, and `blow`
holds it shut (likewise the front-back motion at `-A 90`).  What is then left
to differ from the papers is the mass law and $Q$ (section 2.1).  The
equations also differ in how the resonator is coupled and in what happens
when the lips close (section 5).  The surface density is $\mu = m/(W H)$, so a fixed
$\mu$ needs $n = \mu W H\,2\pi f_s / Q$ for each lip frequency.

## 2. Thresholds and pitch on `samplehorn.imp`

`lipstab` with `-P 10000` (up to 30000 for the last column), lip frequency 50 to
1200 Hz in 10 cent steps, other parameters at their defaults ($W = 10$ mm,
$H = 5$ mm, $Q = 10$, $n = 0.01$, $g = 0.5$ mm).  Pth is `Pth_min` (Pa), and
"cents" is `cents_lo`, the lowest pitch at the threshold (cents from the
resonance) over the lip frequencies where the resonance wins.  `cents_hi` is
left out: for most resonances it is the edge of the search window.

The last column ("Petiot-like", also 1-DOF) is close to the setting of
Petiot et al.: `-A 0 -g 0.5 -Q 5`
and $n$ for $\mu = 1.3$ kg/m² at each lip frequency (one `lipstab` run per lip
frequency, section 4).

| n | fres (Hz) | `-A 45` Pth | cents | `-A 0` Pth | cents | Petiot-like (μ = 1.3, Q = 5) Pth | cents |
|---|---|---|---|---|---|---|---|
| 3 | 195.0 | 441 | +43 | 335 | +42 | 700 | +65 |
| 4 | 242.5 | 508 | +49 | 369 | +48 | 910 | +70 |
| 5 | 310.0 | 680 | +49 | 506 | +47 | 1647 | +68 |
| 6 | 385.0 | 1028 | +36 | 858 | +34 | 4258 | +44 |
| 7 | 442.5 | 1425 | +38 | 1306 | +37 | 11649 | +39 |
| 8 | 500.0 | 1316 | +41 | 1087 | +41 | 6839 | +49 |
| 9 | 570.0 | 1554 | +38 | 1313 | +38 | 9982 | +38 |
| 10 | 632.5 | 2096 | +34 | 1948 | +34 | 28047 | – |
| 11 | 690.0 | 1873 | +37 | 1579 | +37 | 14440 | +37 |
| 12 | 755.0 | 1770 | +40 | 1380 | +40 | 11479 | +38 |
| 13 | 820.0 | 1903 | +31 | 1478 | +31 | 13228 | +37 |
| 14 | 877.5 | 1853 | +34 | 1368 | +34 | 12176 | +30 |

![Threshold and pitch at the threshold for each resonance](../images/lip_models.png)

The threshold is on a log scale.  The Petiot-like line has no pitch at the 10th
resonance, which never has the lowest threshold there.

- All three sound above the resonance at the threshold, as an outward valve
  does.  `-A 45` and `-A 0` give almost the same pitch; the shutter part raises
  the threshold by 8–38 %.
- With a fixed surface density the lips get stiffer as $f^2$, and the
  threshold rises steeply with the resonance (above 10 kPa from the 7th).
  windimp's $m \propto 1/f$ keeps the high register within about 2 kPa.
  Which of the two is closer to real lips is not settled here.
- Up to windimp 1.7.1 `-g` was the vertical opening only, the outward motion
  was closed at rest, and `-A 0` gave thresholds of a few Pa.

### 2.1 Where `-A 0` and the Petiot-like setting differ

Both are the same 1-DOF outward lip; they differ in $Q$ (10 or 5) and in the
mass law ($m \propto 1/f$ with a fixed $n$, or a fixed $\mu$).  Changing one
at a time (resonances 3–14):

| setting | Pth (Pa) | pitch (cents) |
|---|---|---|
| `-A 0` (Q = 10, $m \propto 1/f$) | 335–1948 | +31 to +48 |
| `-A 0` with Q = 5 only | 515–7018 | +34 to +70 |
| `-A 0` with μ = 1.3 kg/m² only (Q = 10) | 250–4540 | +27 to +50 |
| Petiot-like (both) | 700–28047 | +30 to +70 |

![Threshold and pitch: changing Q and the mass law one at a time](../images/lip_models_breakdown.png)

- The pitch follows $Q$: with $Q = 5$ the 3rd to 5th resonances sound about
  +70 cents, with $Q = 10$ about +45, whatever the mass law.
- The thresholds of the high resonances follow the mass law: with a fixed
  $\mu$ the stiffness grows as $f^2$ and they rise to 4–5 kPa at $Q = 10$.
  The lower $Q$ multiplies this, so the Petiot-like setting goes past 10 kPa.

## 3. What can be compared with the papers

The model can be set like theirs (section 1), but not the instrument: the
papers use measured impedances of Bb trumpets (fitted with 11 modes), which
are not published.  With a trumpet bore calculated by `calcimp` one can compare
the pattern over the regimes (the intonation, EFP, and the order of magnitude
of the thresholds), not the numbers.  For the numbers the impedances or their
modal parameters are needed.

## 4. Reproducing

`sample/lipmodels/lip_models.py` runs all the settings and writes
`sample/lipmodels/out/lip_models.csv` and the figures above (needs
matplotlib; `BIN` is the directory of `lipstab`, default the PATH).  By hand:

```sh
lipstab -P 10000 -s 50 -p 1200 -c 10 -f 1000 samplehorn.imp        # -A 45
lipstab -A 0 -P 10000 -s 50 -p 1200 -c 10 -f 1000 samplehorn.imp   # -A 0
# 1-DOF with a fixed surface density: one run per lip frequency
for f in $(python3 -c "print(' '.join(f'{50*2**(i/120):.6f}' for i in range(551)))"); do
  n=$(python3 -c "import math; print(1.3*0.010*0.005*2*math.pi*$f/5)")
  lipstab -A 0 -g 0.5 -Q 5 -n $n -P 30000 -s $f -p $f -f 1000 samplehorn.imp | tail -n +2 | grep -v '^#'
done
```

The rows of the loop are `flip,n,fres,Pth,fosc,cents,win`; Pth is the lowest
`Pth` of each resonance, and cents the lowest `cents` among the rows with
`win` = 1.

## 5. Other differences, and which model to use

The differences that the table of section 1 leaves out, read from the
equations in `src/blow.c` and `src/lipstab.c`.  The numbers in this section
come from the equations, not from runs of `lipstab` or `blow`.

### 5.1 How the resonator is coupled

The papers use $P(j\omega) = Z_\text{in}(j\omega)\,U(j\omega)$ with the
acoustic impedance $Z_\text{in}$ (Pa·s/m³).  windimp's `calcimp` writes
$S_1 Z_\text{in}$ (multiplied by the area of the first section,
[theory](theory.md) section 6), and `blow` and `lipstab` divide it by the cup
area $C_s = \pi C^2/4$ (`-C`, default 20 mm).  The lips therefore see

$$
\frac{S_1}{C_s}\,Z_\text{in}
$$

which equals the papers' impedance only when `-C` is the first diameter of
the bore.  `samplehorn.men` starts at 17 mm, so the default `-C 20` gives a
factor $(17/20)^2 = 0.72$ (`model202611_Bb.men`, 21.37 mm: 1.14).  The
Petiot-like column of section 2 was computed with the default `-C` and
carries this factor.  How much it moves the thresholds has not been
computed yet.

### 5.2 When the lips close

| | windimp | papers |
|---|---|---|
| displacement | $x$, $y$ clipped at 0 (no contact force, no rebound) | $h$ may go negative (the lips overlap); no contact force |
| flow | $u = 0$ when $\sqrt{x^2+y^2} = 0$ | $u = 0$ for $h < 0$ |
| other | upper limits `-x`/`-y`, nonlinear spring `-Y` ($k\,(1 + (x^2+y^2)/Y^2)$) | none |

The motion while the lips are shut differs, so the waveform at large
amplitude and the closed time can differ.  The threshold comes from the
linearization around the static state and does not depend on this.
Mohamed et al. (2024), from the same group, also only set the flow to zero
with $\theta(y) = (|y| + y)/2$ and do not clip the displacement.

### 5.3 Natural frequency when `-A` is neither 0 nor 90

Dividing the front-back equation by $m$, the spring is $k\cos A$, so the
natural angular frequency and $Q$ of that motion are

$$
\omega_x = \omega_s\sqrt{\cos A},\qquad Q_x = Q\sqrt{\cos A}
$$

(replace $\cos$ by $\sin$ for the vertical motion).  The lip frequency given
by `-s` is the natural frequency of a motion only at `-A 0` and `-A 90`; at
the default `-A 45` both motions have 0.84 times the `-s` frequency, and 0.84
times $Q$.  How this relates to the advice for `blow` in [tools](tools.md)
to set the lip 20–25 % below the resonance has not been checked.

### 5.4 How the parameters follow the lip frequency

When the lip frequency changes, windimp keeps $\sqrt{mk} = nQ$ (the
mechanical impedance of the lip) and the damping $n$ fixed; the papers keep
the surface density $\mu_l$ and $Q_l$ fixed.  Per unit area:

| quantity (per area) | papers | windimp (`-A 0`) |
|---|---|---|
| surface density | $\mu_l$ (fixed) | $nQ/(\omega_s W H) \propto 1/f_s$ |
| stiffness | $\mu_l \omega_l^2 \propto f_l^2$ | $nQ\omega_s/(W H) \propto f_s$ |
| damping | $\mu_l \omega_l / Q_l \propto f_l$ | $n/(W H)$ (fixed) |
| static opening by the mouth pressure $P$ | $P/(\mu_l \omega_l^2) \propto 1/f_l^2$ | $P\,W H/k \propto 1/f_s$ |

With the usual values (papers: $\mu_l = 1.3$ kg/m², $Q_l = 5$; windimp:
$n = 0.01$, $Q = 10$, $W = 10$ mm, $H = 5$ mm) the two surface densities meet
at about 245 Hz.  The static opening is for $P = 2000$ Pa in both.

| lip frequency (Hz) | surface density papers / windimp (kg/m²) | stiffness papers / windimp (MN/m³) | damping papers / windimp (N·s/m³) | static opening papers / windimp (mm) |
|---|---|---|---|---|
| 100 | 1.3 / 3.18 | 0.51 / 1.26 | 163 / 200 | 3.90 / 1.59 |
| 245 | 1.3 / 1.30 | 3.08 / 3.08 | 400 / 200 | 0.65 / 0.65 |
| 500 | 1.3 / 0.64 | 12.8 / 6.28 | 817 / 200 | 0.16 / 0.32 |
| 1000 | 1.3 / 0.32 | 51.3 / 12.6 | 1634 / 200 | 0.04 / 0.16 |

At 1000 Hz the papers' lip is about 4 times stiffer than windimp's and opens
a quarter as much under the mouth pressure, which is why a fixed surface
density raises the thresholds of the high resonances in section 2.1.

### 5.5 Which model to use

| purpose | model | setting and caveats |
|---|---|---|
| compare with the thresholds or regimes of Petiot, Fréour, Velut et al. | papers' | the Petiot-like setting of section 2, plus `-C` equal to the first diameter of the bore (5.1) |
| rank instruments by measured impedances | papers' | `lipstab` reads `freq,real,imag` rows, so measured values multiplied by $S_1$ should work (not tried) |
| compare design variants of a bore | both | `calcimp` feeds both directly; some measures change direction with the lip setting ([evaluation](evaluation.md) 3.0.2), so run the papers' model alongside |
| play the high register (above the 7th resonance) at realistic mouth pressures | windimp's | keep $m \propto 1/f$; which is closer to real lips is not settled |
| study how a player adjusts the lips by ear | windimp's | `blow -L`, `-j`, `-K`, `-R`, `-F`; the virtual players of the papers have fixed parameters |
| valves sounding below the resonance, or mixed with the outward motion | windimp's | vary `-A` from 0 to 90; the papers' model is outward only |
| closed time or waveform at large amplitude | choose by purpose and state which | section 5.2 |

## References

- J.-F. Petiot, M. Roatta, V. Fréour, K. Arimoto, "Contribution of machine
  learning and physics-based sound simulations for the characterization of
  brass instruments", Forum Acusticum 2023.
- J.-F. Petiot, V. Fréour, K. Arimoto, "Numerical design of a trumpet
  leadpipe: from the numerical model to the evaluation of the hardware
  prototype", Forum Acusticum 2025.
- M. Mohamed, V. Fréour, C. Vergez, K. Arimoto, V. Emiya, B. Cochelin,
  "Prediction of trumpet performance descriptors using machine learning",
  Acta Acustica 8, 65 (2024).
