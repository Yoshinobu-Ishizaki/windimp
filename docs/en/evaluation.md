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
own centre rather than the equal-tempered note.

1. Middle state: at a fixed pressure the lip frequency is swept slowly over
   30 s (the sound runs on), and the lip of the largest level on the partial
   is taken (smoothed over 1 s; the top is a flat plateau).  The pressure
   where that level is 150 dB in the mouthpiece is the middle pressure; the
   frequency sounded there is the pitch centre.
2. Range: from the middle state the pressure is moved in 40 s up to 4000 Pa
   and down to 200 Pa while `blow -L` corrects one parameter only to hold the
   centre.  The range ends where the pitch leaves ±5 cents for more than
   0.3 s.  `pitch_center.py N [s|g|Q|H]`, about a minute per partial.

Held by the lip frequency (`-j s`); centres in cents from the equal-tempered
Bb3, F4, Bb4 (a' = 442 Hz):

| s | 4th centre | 4th range | 6th centre | 6th range | 8th centre | 8th range |
|---|---|---|---|---|---|---|
| −1 | +17.9 | 502-1553 Pa (9.8 dB) | −39.5 | 775-3060 Pa (11.9 dB) | −28.3 | 1111-3645 Pa (10.3 dB) |
| 0 | +24.9 | 505-1540 Pa (9.7 dB) | −46.5 | 765-3061 Pa (12.0 dB) | −28.4 | 1109-3694 Pa (10.5 dB) |
| 1.75 | +26.7 | 507-1545 Pa (9.7 dB) | −56.1 | 750-2994 Pa (12.0 dB) | −28.6 | 1095-4000+ Pa (11.3 dB) |
| 3 | +29.0 | 511-1562 Pa (9.7 dB) | −56.2 | 744-2970 Pa (12.0 dB) | −28.5 | 1086-4000+ Pa (11.3 dB) |

![holding the centre of f' with the lip frequency](../images/evaluation_center6.png)

The absolute centre is set by the lip model, not by the instrument: the
resonances are within ±20 cents of equal temperament (the 6th at 350-355 Hz),
while the centre moves with the lip angle and opening (6th of s = 1.75 at
1200 Pa: −50 cents from the resonance with `-A 60`, +44 to +90 cents with
`-A 0`, +74 cents with `-A 75 -g 0.5`).  `-A 60` is mostly the shutter, an
inward-striking valve, which sounds below the resonance; real lips sound
slightly above.  Only differences between instruments with the same lip, and
intervals between partials, are meaningful.

A bulging mouthpipe raises the centre of the 4th and lowers that of the 6th
(their interval changes by about 27 cents, which the slide cannot correct);
the ranges hardly change.  The upper end is where the oscillation stops being
periodic, not a jump to another partial.

Held by the rest opening `-g` (`-j g`) the centre of the 6th and 8th is kept
within ±1 cent over nearly all of 200-4000 Pa (26 dB), with `g` growing about
in proportion to the pressure (0.2 → 3.3 mm): the force closing the shutter
grows with the pressure, and an opening growing with it keeps the mean state
of the lip.  For the 4th the range with `-g` is narrower (5-9 dB).  `-j Q`
needs unrealistic Q (3-57), `-j H` gives narrow ranges.  In this model the
lip frequency selects the partial and its pitch, and the opening holds the
pitch through the dynamics.

![holding the centre of f' with -g](../images/evaluation_center6_g.png)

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
pitch range of `blow -R` are noisy as calculated now.

## 5. Caveats

- One lip setting only; the sound is the pressure in the mouthpiece, not the
  radiated sound.
- The next step is to compare with instruments whose playing qualities are known.

## 6. Reproduce

```sh
cd sample/model202611
BIN=../../src sh evaluate.sh                 # about 10 min, results in out/
uv run --with marimo --with numpy --with matplotlib marimo edit explore.py
```
