# How easily an instrument speaks (blow and lipstab)

A first exploration of numbers for how easily the notes of an instrument
speak, with `lipstab` (linear stability) and `blow` (nonlinear time-domain
synthesis).  Four horns that differ only in the mouthpipe were calculated to
see which measures tell them apart.  `sample/model202611/evaluate.sh`
repeats the calculation and `explore.py` (a marimo notebook) shows the plots
and plays the sounds.  The Japanese page [evaluation](../ja/evaluation.md)
has the same content with more discussion.

## 1. Instruments

- **model202611** (Bb, right hand in the bell), a model of
  [horn_design](https://github.com/Yoshinobu-Ishizaki/horn_design); its mensur
  [`impedance/model202611/model202611_Bb.men`](https://github.com/Yoshinobu-Ishizaki/horn_design/blob/5850031ed22fd832864a1770812214a5fcf9110a/impedance/model202611/model202611_Bb.men)
  is copied to `sample/model202611/`.
- Only the bulge $s$ of the log-type mouthpipe ($D(x) = d_0 + (d_1 - d_0)\ln(1 + (e^s - 1)x/L)/s$,
  ⌀7.5 → ⌀12 over 450 mm from the mouthpiece exit) is changed by
  `mouthpipe_variants.py`: $s$ = −1, 0 (straight taper), 1.75 (the model) and 3.
- Lip `-A 60 -g 1`, other lip options at their defaults; impulse responses at
  44100 Hz (`calcimp -m 22050`).

## 2. Measures

| measure | meaning | tool |
|---|---|---|
| `Pth_min` | lowest mouth pressure at which the resonance starts to sound | `lipstab -r 44100` (seconds) |
| `width`, `lip_width` | pitch range and lip range where the resonance wins | `lipstab` |
| gain = prms/P | how much sound pressure the mouth pressure gives | `blow -M` (0.06 s per point) |
| `P_on`, `P_up_leave` | crescendo: where the resonance starts and where the sound leaves it; the difference is the dynamic range on that note | `blow -R` (100 → 4000 → 100 Pa in 8 s) |
| `P_off`, `hyst` | decrescendo: the lowest pressure where it still sounds, and `P_on − P_off`; both depend strongly on the sweep rate (3.0: with slow sweeps both ends approach the threshold and `hyst` vanishes) | `blow -R` |

## 3. Results

| s | Pth 4th / 6th / 8th / 10th [Pa] | gain at 2000 Pa, 4th / 6th / 8th / 10th | P_up_leave − P_on 5th / 6th / 7th / 9th [Pa] | hyst 5th / 6th / 7th / 9th [Pa] |
|---|---|---|---|---|
| −1 | 451 / 803 / 1138 / 1566 | 1.20 / 0.79 / 0.66 / 0.34 | 1345 / 1560 / 1424 / 995 | 565 / 604 / 644 / 644 |
| 0 | 447 / 792 / 1136 / 1562 | 1.20 / 0.81 / 0.67 / 0.34 | 1541 / 1424 / 1267 / 976 | 507 / 566 / 624 / 644 |
| 1.75 | 443 / 777 / 1122 / 1546 | 1.21 / 0.83 / 0.68 / 0.38 | 2087 / 1130 / 1208 / 936 | 429 / 507 / 585 / 604 |
| 3 | 442 / 770 / 1111 / 1529 | 1.22 / 0.84 / 0.69 / 0.39 | 2418 / 1053 / 1189 / 897 | 448 / 507 / 546 / 585 |

![apparent loop of the 6th resonance in an 8 s sweep](../images/evaluation_loop6.png)

This loop is **not hysteresis**: with slow sweeps the up and down curves coincide (3.0); its width is the time the oscillation takes to grow and decay.

The lip of each `blow -R` sweep is the same for all instruments (the lowest
`lipstab` threshold of the original s = 1.75, `out/lip_ref.csv`).

- Higher resonances need more pressure and have a narrower pitch range.
  In a crescendo each note moves up at about 1.5-2.5 times its onset pressure;
  in a decrescendo of the 8 s sweep it holds down to 35-60 % of it, but
  this is a delay of the sweep (3.0).
- A bulging mouthpipe raises the gain above the 6th resonance (10th: +15 %),
  lowers the thresholds and onsets there by 2-7 %, widens the pressure range
  of the 5th resonance (1345 to 2418 Pa) but narrows those of the 6th to 9th
  (6th: 1560 to 1053 Pa), and makes the apparent loops of the 8 s sweeps
  smaller (a faster growth and decay, not hysteresis).

### 3.0 Playable range (mouth pressure with a fixed lip)

With slower sweeps the pressure where a decrescendo stops and where a
crescendo starts both approach the `lipstab` threshold (6th, s = 0: 8 s round
trip 607 / 1172 Pa, 96 s 734 / 922 Pa, threshold 777 Pa): this lip model has
no hysteresis within a partial, the `hyst` of an 8 s sweep is the time the
oscillation takes to grow or decay, and the pitch follows the same curve up
and down.  The hysteresis is between partials.

So the **playable range** with a fixed lip is taken from the `lipstab`
threshold up to the pressure where a slow crescendo (100 → 4000 Pa in 32 s)
leaves the partial (`playable.py`, 2-3 minutes; the upper end changes by only
5 % between 8 s and 96 s sweeps).

![playable range and the pitch of f'](../images/evaluation_playable.png)

| range [dB] | 4th Bb3 | 5th D4 | 6th F4 | 7th Ab4 | 8th Bb4 | 9th C5 | 10th D5 | 11th E5 |
|---|---|---|---|---|---|---|---|---|
| s = −1 | 16.3 | 11.2 | 10.3 | 9.2 | 7.6 | 6.4 | 5.7 | 5.9 |
| s = 0 | 16.1 | 12.1 | 9.9 | 8.7 | 7.5 | 6.4 | 5.6 | 5.9 |
| s = 1.75 | 17.1 | 13.4 | 9.3 | 8.8 | 7.4 | 6.2 | 5.4 | 5.4 |
| s = 3 | 18.2 | 14.0 | 8.9 | 8.6 | 7.4 | 6.1 | 5.1 | 5.1 |

A bulging mouthpipe widens the range of the 4th and 5th and narrows it from
the 6th up.  The pitch of f' (cents from the equal-tempered F4 = 350.82 Hz,
a' = 442 Hz) rises from about −50 cents at the onset to +125 cents at 2500 Pa
with the lip fixed.

### 3.0.1 Pitch centre and the range that keeps it

As the tuning slide can correct the pitch, the reference is the instrument's
own centre (the "tsubo") rather than the equal-tempered note.

1. Centre: at a fixed pressure the lip frequency is swept slowly over 45 s
   (the sound runs on).  Within ±50 cents of the resonance, the centre is
   where the pitch depends least on the lip: the smallest local slope
   d(cents played)/d(cents of the lip).  If that slope is above 0.2 the
   partial has no definite centre, and, as a player would, the
   equal-tempered note (a' = 442 Hz) is taken.  The middle pressure gives
   150 dB in the mouthpiece at the centre.  (A first try took the largest
   level as the centre; the level grows steadily as the lip falls, so its
   maximum was the edge just before the drop to the partial below.)
2. Range: from the middle state the pressure is moved in 40 s up to 4000 Pa
   and down to 200 Pa while `blow -L` corrects one parameter only to hold the
   centre; the range ends where the pitch leaves ±5 cents for more than
   0.3 s.  `pitch_center.py N [s|g|Q|H]`.

Lip `-A 60 -g 1`, held by the lip frequency.  Smallest slope, and the span of
pitch the lip frequency alone can reach (cents from equal temperament):

| s | 4th Bb3 | 6th F4 | 8th Bb4 | 10th D5 |
|---|---|---|---|---|
| −1 | 0.25, +159..−252 | 0.48, +129..−121 | 0.50, +107..−73 | 0.31, +90..−89 |
| 0 | 0.26, +149..−255 | 0.50, +89..−121 | 0.51, +103..−81 | 0.29, +74..−89 |
| 1.75 | **0.01** (centre +56), +203..−248 | 0.51, +115..−136 | 0.51, +98..−83 | 0.32, +92..−81 |
| 3 | **0.02** (centre +39), +210..−247 | 0.47, +131..−129 | 0.52, +104..−86 | 0.34, +85..−72 |

Ranges held: 4th 10 dB (489-1601 Pa for s = 0), 6th 12 dB (794-3183 Pa),
8th 11 dB and 10th 8.3 dB (both up to 4000 Pa and more), nearly the same
for all s.

![holding f' with the lip frequency](../images/evaluation_center6.png)

In this model most partials have no definite centre: the pitch follows the
lip nearly in proportion (slope 0.3-0.9), and the lip alone bends the 4th by
about 400 cents, the 6th by 250, the 8th by 185 and the 10th by 160.  The
bending narrows toward the higher partials, but far less than on a real Bb
horn, where the 8th hardly moves; the coupling of lip and air column (lip Q,
mass) may be too weak (with `-Q 5` the slope of the 10th drops to 0.24).  A
bulging mouthpipe (s = 1.75, 3) gives the 4th a flat part, where the pitch
stays at +40 to +56 cents while the lip moves from 278 to 268 Hz; its cause is
not yet known.

Held by the rest opening `-g` (`-j g`; with `-A 60` only, as at `-A 0` the
shutter has no spring and `-g` does nothing) the 6th and 8th stay within ±1
cent over nearly all of 200-4000 Pa (26 dB), with `g` growing about in
proportion to the pressure (0.2 → 3.3 mm).  For the 4th the range is 5-9 dB.
`-j Q` needs unrealistic Q (3-57), `-j H` gives narrow ranges.

![holding f' with -g](../images/evaluation_center6_g.png)

### 3.0.2 The same trends with another lip?

The playable ranges of 3.0 were recalculated once with two other lips
(`LIP="-A 45 -g 0.5"` or `"-A 60 -g 1 -Q 5"` for `playable.py`, the lip
frequencies from `lipstab` with that lip in `lip_ref_<lip>.csv`).  Ranges in
dB for s = −1 / 0 / 1.75 / 3:

| | `-A 60 -g 1` | `-A 45 -g 0.5` | `-A 60 -g 1 -Q 5` |
|---|---|---|---|
| 4th | 16.3 / 16.1 / 17.1 / 18.2 | 3.7 / 3.1 / 4.8 / 5.4 | 7.0 / 7.1 / 7.4 / 7.6 |
| 5th | 11.2 / 12.1 / 13.4 / 14.0 | 2.6 / 2.5 / 3.1 / 4.2 | 8.0 / 8.9 / 10.1 / 9.7 |
| 6th | 10.3 / 9.9 / 9.3 / 8.9 | 2.3 / 3.6 / 5.0 / − | 10.1 / 7.9 / 7.3 / 7.0 |
| 7th | 9.2 / 8.7 / 8.8 / 8.6 | 3.6 / 3.5 / 3.0 / 2.7 | 8.8 / 6.9 / 7.3 / 7.0 |
| 8th | 7.6 / 7.5 / 7.4 / 7.4 | 2.6 / 2.6 / 2.4 / 2.4 | 5.9 / 5.8 / 5.9 / 5.9 |
| 10th | 5.7 / 5.6 / 5.4 / 5.1 | 2.0 / 2.0 / 1.8 / 1.7 | 4.1 / 4.1 / 4.0 / 3.7 |
| 11th | 5.9 / 5.9 / 5.4 / 5.1 | 2.3 / 2.2 / 2.0 / 1.9 | 4.4 / 4.4 / 4.0 / 3.8 |

The absolute ranges depend strongly on the lip (4th: 3-18 dB).  That a
bulging mouthpipe widens the 4th and 5th and narrows the 7th and above holds
for all three lips; for the 6th the direction depends on the lip.

### 3.1 How the lip parameters act (2nd to 12th resonance)

From a base setting per partial (`-A 60 -g 1`, the other lip options at the
`blow` defaults, the lip frequency of the lowest `lipstab` threshold, 1.5
times that threshold as mouth pressure) one parameter at a time is varied and
it is recorded where the sound stays on the target partial (`param_ranges.py`,
about 1500 sounds of 1.5 s, 3-4 minutes).

![range of each parameter that sounds the target partial](../images/evaluation_param_ranges.png)

Narrow and strong: the spring angle `-A` (52.5-67.5° from the 3rd up), the
lip viscosity `-n` (0.87-1.17 times the base for most partials; with `-Q` fixed it also scales the
lip mass and stiffness), the width `-W` (8-10 mm) and the lip frequency (0.9-1.05
times the base at the 10th-12th).  Medium: `-g` (up to 1.5 mm), `-Q` (6-16), the
mouth pressure (1-2 times the threshold, 4-5 times for low partials) and `-H`
(wide for low partials, 4-5 mm from the 10th).  Hardly any effect: `-D` and the
cup diameter `-C`.  Only one parameter is varied at a time.

## 4. Which measures look useful

The `lipstab` threshold (fast, no noise, orders even small differences) and the
`blow -M` gain (large differences) per resonance, then a `blow -R` crescendo
for the notes of interest.  The lip range of `blow -M`, the level range and the
pitch range of `blow -R` are noisy as calculated now.  The playable range
(3.0) is promising: its trend with s holds for the 4th, 5th and the 7th and
above with other lips (3.0.2), though its absolute value depends on the lip.
The pitch centre is not used: it is not definite in this model.

## 5. Caveats

- The lip model is kept simple on purpose (two springs set by one angle
  `-A`; frequencies, Q and mass of the two directions are not independent).
  A richer model would add parameters with no measurements to fix them, and
  players differ anyway.  So: absolute values (pitch centre, lip frequency,
  threshold, ranges in dB) are not used to judge an instrument, only
  differences between instruments and between partials; all instruments use
  the same lip; a conclusion is checked once with another lip (3.0.2) and
  marked as lip-dependent when it changes; the pitch centre ("tsubo") is not
  a measure, the centre is the equal-tempered note.
- The sound is the pressure in the mouthpiece, not the radiated sound.
- The next step is to compare with instruments whose playing qualities are known.

## 6. Reproduce

```sh
cd sample/model202611
BIN=../../src sh evaluate.sh                 # about 10 min, results in out/
uv run --with marimo --with numpy --with matplotlib marimo edit explore.py
```
