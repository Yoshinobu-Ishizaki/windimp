# How easily an instrument speaks (blow and lipstab)

A first exploration of numbers for how easily the notes of an instrument
speak, with `lipstab` (linear stability) and `blow` (nonlinear time-domain
synthesis).  Four horns that differ only in the mouthpipe were calculated to
see which measures tell them apart.  `sample/model202611/evaluate.sh`
repeats the calculation and `explore.py` (a marimo notebook) shows the plots
and plays the sounds.  The Japanese page [evaluation](../ja/evaluation.md)
has the same content with more discussion.

The numbers on this page were calculated up to windimp 1.7.1, when `-g` was
the rest opening of the vertical motion only.  Since then `-g` is split by the
spring angle (see [tools](tools.md#blow)), so the same options give other
numbers.

## 1. Instruments

- **model202611** (Bb, right hand in the bell), a model of
  [horn_design](https://github.com/Yoshinobu-Ishizaki/horn_design); its mensur
  [`impedance/model202611/model202611_Bb.men`](https://github.com/Yoshinobu-Ishizaki/horn_design/blob/5850031ed22fd832864a1770812214a5fcf9110a/impedance/model202611/model202611_Bb.men)
  is copied to `sample/model202611/`.
- Only the bulge $s$ of the log-type mouthpipe ($D(x) = d_0 + (d_1 - d_0)\ln(1 + (e^s - 1)x/L)/s$,
  ⌀7.5 → ⌀12 over 450 mm from the mouthpiece exit) is changed by
  `mouthpipe_variants.py`: $s$ = −1, 0 (straight taper), 1.75 (the model) and 3.
- Lip `-A 60 -g 1` (except in 3.0.2), other lip options at their defaults; impulse responses at
  44100 Hz (`calcimp -m 22050`).

## 2. Measures

| measure | meaning | tool |
|---|---|---|
| `Pth_min` | lowest mouth pressure at which the resonance starts to sound | `lipstab -r 44100` (seconds) |
| `width`, `lip_width` | pitch range and lip range where the resonance wins | `lipstab` |
| gain = prms/P | how much sound pressure the mouth pressure gives | `blow -M` (a 1.5 s sound per point, about 0.06 s of computing) |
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
  lowers the thresholds and onsets there by 2-7 % (with this lip; see 3.0.2), widens the pressure range
  of the 5th resonance (1345 to 2418 Pa) but narrows those of the 6th to 9th
  (6th: 1560 to 1053 Pa), and makes the apparent loops of the 8 s sweeps
  smaller (a faster growth and decay, not hysteresis).
- These are for this lip. What holds for all three lips tried (3.0.2) is
  only that a bulge widens the playable range of the 4th and 5th
  resonances and narrows that of the 7th and 9th to 11th; the direction of
  the thresholds and of the 3rd and 6th depends on the lip.

### 3.0 Playable range (mouth pressure with a fixed lip)

With slower sweeps the pressure where a decrescendo stops and where a
crescendo starts both approach the `lipstab` threshold (6th, s = 0: 8 s round
trip 607 / 1172 Pa, 96 s 734 / 922 Pa, threshold 794 Pa; onsets 1000 / 915 / 864 Pa and offsets
700 / 737 / 760 Pa for 18 / 60 / 180 s round trips both approach about 790 Pa): this lip model has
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
| s = −1 | 16.3 | 11.2 | 10.3 | 9.2 | 7.6 | 6.4 | 5.7 | 4.1 |
| s = 0 | 16.1 | 12.1 | 9.9 | 8.7 | 7.5 | 6.4 | 5.6 | 4.2 |
| s = 1.75 | 17.1 | 13.4 | 9.3 | 8.8 | 7.4 | 6.2 | 5.4 | 3.6 |
| s = 3 | 18.2 | 14.0 | 8.9 | 8.6 | 7.4 | 6.1 | 5.1 | 3.2 |

A 60 s instead of 64 s sweep changes the ranges by up to about 0.2 dB (the
noise of the calculation).  The lip of the 11th is 825 Hz (the `lipstab`
search now goes up to 1000 Hz instead of 800 Hz).  The 3rd is unreliable at
s = 1.75 and 3 (it changes by 7.6 dB with the sweep time).

A bulging mouthpipe widens the range of the 4th and 5th and narrows the
6th, 7th and 9th-11th; the 8th changes within the noise.  See 3.0.2 for what
holds with other lips.  The pitch of f' (cents from the equal-tempered F4 = 350.82 Hz,
a' = 442 Hz) rises from about −50 cents at the onset to +125 cents at 2500 Pa
with the lip fixed.

### 3.0.1 Range that keeps the equal-tempered pitch (no definite centre)

Result first: in this model the lip has no "tsubo", a point where the pitch
depends little on the lip, on most partials.  The centre is therefore the
equal-tempered note (a' = 442 Hz), and the measure is how far the pressure can
move while one parameter alone keeps that pitch.

The search for a tsubo: the lip frequency was swept slowly from high to low
over 45 s at a fixed pressure, and within ±50 cents of the resonance the
smallest slope d(cents played)/d(cents of the lip) was looked for.  It is
0.25-0.5 for the 4th to 10th, hardly ever below 0.2.  The 4th has a flat part
at +49 to +56 cents for every s, found or not depending on whether the search
window reaches it; it is not taken as a centre.  The lip alone moves the pitch
up to the boundaries between partials (the midpoints to the neighbouring
resonances), so the reachable span measures the spacing of the partials, and
sweeping from high to low adds the region where two partials are both stable
(wider than the `lipstab` `width`).  Measured the same way, lowering the lip Q
from 10 to 5 lowers the slope near the 10th resonance from 0.48 to 0.24.  (A
first try took the largest level as the centre; the level grows steadily as
the lip falls, so its maximum was the edge just before the drop to the
partial below.)  Players can bend the 6th by about a semitone too, so the
tsubo is not a measure.

Range: the middle pressure gives 150 dB in the mouthpiece on the centre; from
there the pressure is moved in 40 s up to 4000 Pa and down to 200 Pa while
`blow -L` corrects one parameter only; the range ends where the pitch leaves
±5 cents for more than 0.3 s (`CENTER=et pitch_center.py N [s|g|Q|H]`).

Held by the lip frequency (`-j s`): 4th 10.3 dB (about 490-1600 Pa), 6th
12.1 dB (about 790-3200 Pa), 8th 11.1 dB and 10th 8.3-8.5 dB (both up to
4000 Pa and more), the same within 0.2 dB for all s.  The upper end is where
the oscillation stops being periodic, not a jump to another partial.

![holding f' with the lip frequency](../images/evaluation_center6.png)

Held by the rest opening `-g` (`-j g`; with `-A 60` only, as at `-A 0` the
shutter has no spring and `-g` does nothing) the 6th and 8th stay on the
centre over all of 200-4000 Pa (26 dB and more), `g` growing about in
proportion to the pressure (6th: 0.16 → 3.2 mm); the 4th keeps about 10 dB
(9.7-10.3 dB).  `-j Q` needs unrealistic Q (3-57) and `-j H` gives narrow
ranges (both found with the earlier centre).

![holding f' with -g](../images/evaluation_center6_g.png)

### 3.0.2 The same trends with another lip?

The playable ranges of 3.0 were recalculated once with two other lips (see 6
for the commands).  Ranges in dB for s = −1 / 0 / 1.75 / 3; "−" means the
target partial did not sound in the slow crescendo; the noise is about 0.2 dB:

| | `-A 60 -g 1` | `-A 45 -g 0.5` | `-A 60 -g 1 -Q 5` |
|---|---|---|---|
| 3rd | 9.6 / 9.8 / 2.3 / 2.3 | 6.0 / − / 6.9 / 6.5 | 6.1 / 6.1 / 5.8 / 5.8 |
| 4th | 16.3 / 16.1 / 17.1 / 18.2 | 3.7 / 3.1 / 4.8 / 5.4 | 7.0 / 7.1 / 7.4 / 7.6 |
| 5th | 11.2 / 12.1 / 13.4 / 14.0 | 2.6 / 2.5 / 3.1 / 4.2 | 8.0 / 8.9 / 10.1 / 9.7 |
| 6th | 10.3 / 9.9 / 9.3 / 8.9 | 2.3 / 3.6 / 5.0 / − | 10.1 / 7.9 / 7.3 / 7.0 |
| 7th | 9.2 / 8.7 / 8.8 / 8.6 | 3.6 / 3.5 / 3.0 / 2.7 | 8.8 / 6.9 / 7.3 / 7.0 |
| 8th | 7.6 / 7.5 / 7.4 / 7.4 | 2.6 / 2.6 / 2.4 / 2.4 | 5.9 / 5.8 / 5.9 / 5.9 |
| 9th | 6.4 / 6.4 / 6.2 / 6.1 | 1.9 / 1.8 / 1.7 / 1.7 | 4.8 / 4.8 / 4.7 / 4.6 |
| 10th | 5.7 / 5.6 / 5.4 / 5.1 | 2.0 / 2.0 / 1.8 / 1.7 | 4.1 / 4.1 / 4.0 / 3.7 |
| 11th | 4.1 / 4.2 / 3.6 / 3.2 | 2.3 / 2.2 / 2.0 / 1.9 | 3.8 / 3.8 / 3.3 / 3.1 |

The absolute ranges depend strongly on the lip (4th: 3-18 dB).  Comparing
the ends (s = −1 and 3), all three lips agree that a bulging mouthpipe widens
the 4th and 5th and narrows the 7th, 9th, 10th and 11th, though some rows are
not monotonic in between and the 9th changes by only 2-3 times the noise.
The 8th does not change; the 3rd and 6th depend on the lip.  The thresholds
(the lower ends) fall with a bulging mouthpipe for `-A 60 -g 1` and `-Q 5`
but rise for the 4th-7th with `-A 45 -g 0.5` (6th: 1162 → 1237 Pa): their
direction depends on the lip too.

### 3.1 How the lip parameters act (2nd to 12th resonance)

One parameter is varied at a time, so a lip that changes several at once
(such as `-A 45 -g 0.5` of 3.0.2) can sound outside these ranges.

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

The playable range per partial (3.0, `playable.py`) is the main measure: its
trend with s holds for the 4th, 5th, 7th and 9th-11th with other lips (3.0.2),
though its absolute value depends on the lip.  The `lipstab` threshold (fast,
no noise) and the `blow -M` gain go with it, but the direction of the
threshold changes with the lip.  The range that keeps the equal-tempered
pitch (3.0.1) hardly differs between the mouthpipes.  The pitch centre is not
used: it is not definite in this model.  The onset, offset and `hyst` of the
8 s `blow -R` sweeps depend on the sweep rate (`P_on` about 45 % high) and are
replaced by the playable range; the lip range of `blow -M`, the level range
and the pitch range of `blow -R` are noisy.

### 4.1 Playable range and gain per partial

The two measures kept for evaluation, the playable range (3.0) and the gain of
`blow -M`, side by side for the four instruments (`summary_plot.py`).

![Playable range and gain per partial](../images/evaluation_summary.png)

Top left: the playable range (`-A 60 -g 1`, as in the table of 3.0).  Top
right: the gain at 2000 Pa mouth pressure (the largest over the lip frequency,
as in the table of 3).  Bottom: the difference from the original model
(s = 1.75), in dB for the range (grey: the ±0.2 dB noise) and in % for the
gain.  The 3rd partial is left out (its lip frequency does not suit it, 3.0);
the 11th does not sound at 2000 Pa within the lip frequencies of `blow -M`
(150-750 Hz), so it has no gain.

- The **playable range** widens with the bulge on the 4th and 5th (5th:
  +2.8 dB from s = -1 to 3) and narrows on the 6th, 7th and 9th-11th; the 8th
  is within the noise.  Lower partials gain room, higher ones lose it; with
  other lips this holds for the 4th, 5th, 7th and 9th-11th (3.0.2).
- The **gain** grows with the bulge on every partial from the 4th to the 10th,
  always in the order of s: by 1-2 % on the 4th and 5th, more on the 6th, 7th
  and 10th (7th: +11 %, 10th: +15 % from s = -1 to 3).  On most partials
  s = -1 and 0 are close, and so are 1.75 and 3.  The gain has not been
  checked with other lips yet.
- So a bulging mouthpipe makes the higher partials louder for the same
  pressure but narrows the pressure range they hold: the two measures move
  in opposite ways there, and both are needed.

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
BIN=../../src uv run --with numpy --with matplotlib python playable.py   # 3.0
for n in 4 6 8 10; do CENTER=et BIN=../../src uv run --with numpy --with matplotlib python pitch_center.py $n; done      # 3.0.1
for n in 4 6 8; do CENTER=et BIN=../../src uv run --with numpy --with matplotlib python pitch_center.py $n g; done       # 3.0.1 (-g)
BIN=../../src uv run --with numpy --with matplotlib python param_ranges.py   # 3.1
uv run --with matplotlib python summary_plot.py   # 4.1 (from evaluate.sh and playable.py)
# 3.0.2: lip_ref of another lip (<lip> = the options without spaces and -), then playable.py
(cd out && ../../../src/lipstab -A 45 -g 0.5 -s 80 -p 1000 -c 5 -r 44100 model202611_Bb_s+1.75.imp > lip_ref_A45g0.5.csv)
LIP="-A 45 -g 0.5" BIN=../../src uv run --with numpy --with matplotlib python playable.py
uv run --with marimo --with numpy --with matplotlib marimo edit explore.py
```
