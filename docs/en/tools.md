# Tool reference

[日本語](../ja/tools.md) · [Docs index](../../README.md#documentation)

Every tool is a command-line program; `PROGRAM -h` prints its usage (in
Japanese) and `PROGRAM -v` the version.  Lines in `console` blocks that start
with `$ ` are run by `make check` (see [testing](testing.md)); they are executed
inside a copy of [`sample/`](../../sample/), and their output is compared with
`tests/expected/`.  Only the first lines of each output are shown here.

| group | tools |
|-------|-------|
| [Acoustics](#acoustics) | `calcimp` `calcspd` `imppeak` `imp2drsp` `imp2adm` `imp2corr` `imp2impls` `impls2imp` `resppeak` `blow` `lipstab` `sfft` `formant` |
| [Mensur utilities](#mensur-utilities) | `menlen` `menvol` `men2xy` `xy2men` `reversemen` `zmen2men` `righthand` |
| [XY utilities](#xy-utilities) | `reslice` `intrplte` `smoothing` `xysort` |

## Acoustics

### `calcimp` — input impedance

```text
calcimp [-m maxfreq] [-s step | -n count] [-t temp] [-O]
        [-R pipe|buffle|none] [-D wall|none] [-o out | -o -] file.men
```

Reads a [mensur](file-formats.md#men--mensur-bore-profile) (plain or
[extended](zmensur.md)) and writes the input impedance to `file.imp`
(the input name with its extension replaced).  Theory:
[theory](theory.md).

| option | meaning |
|--------|---------|
| `-m f` | highest frequency, default 2000 Hz |
| `-s df` | frequency step, default 2.5 Hz |
| `-n N` | number of steps (overrides `-s`: step = max / N) |
| `-t T` | temperature in °C, default 24 |
| `-O` | write the pressure ratio end/input instead of the impedance |
| `-R` | radiation model: `pipe` (default, unflanged), `buffle` (infinite flange), `none` |
| `-D` | `wall` (default) includes wall loss, `none` switches it off |
| `-o f` | output file; `-` writes to standard output |
| `-V` | verbose |

```console
$ calcimp dansa.men
$ calcimp -O dansa.men
```

```text
freq,imp.real,imp.imag,mag
0.000000,0.0000000000E+00,0.0000000000E+00,0.0000000000E+00
2.500000,2.0032400420E+00,1.5910469949E+01,2.4101967034E+01
```

### `calcspd` — pressure distribution

```text
calcspd [-t temp] [-p step] [-s] [-m] (-f freq | -r file.res) [-o out] file.men
```

Sound pressure level along the bore for one or several frequencies.  `-p`
divides the mensur into pieces of that length in mm (default 1), `-s` adds the
diameter steps (to match `men2xy -s`), `-m` also prints the mensur as XY
columns, `-r file.res` takes the frequencies from the peaks of an
[`imppeak`](#imppeak--impedance-peaks) result.  One of `-f` and `-r` is required.

```console
$ calcspd -f 440 dansa.men
$ calcspd -t 20 -p 2 -f 440 dansa.men
$ calcspd -s -f 440 dansa.men
```

```text
SPD created from dansa.men
% 1FRQ(440.000000),
-33.979400,
-33.937393,
```

### `imppeak` — impedance peaks

```text
imppeak [-f points] [-n] [-d] [-o out.res] file.imp
```

Finds the resonance peaks of a `.imp` file, refines them by a polynomial fit
(`-f` points on each side, default 3; `-n` disables the fit) and writes the
[`.res` table](file-formats.md#res--peak-table-imppeak) (default: input name
with `.res`).  With `-d` the peaks of the driver's response
([`imp2drsp`](#other-impedance-tools), low-pass filtered) are searched instead.

```console
$ imppeak -o peak.res test.imp
$ imppeak -d -o peak_d.res test.imp
$ imppeak -n -o peak_n.res test.imp
```

```text
peaks of test.imp
%No,NOTE,HEIKINRITU,FRQ,CENT,dB
1,Eb,155.563492,83.066620,-1086.195323,77.472913
2,Eb,311.126984,253.253643,-356.304603,72.921141
```

### Other impedance tools

All read the `.imp` format and write to standard output.

| tool | purpose |
|------|---------|
| `imp2drsp [-L] [-H] file.imp` | driver's response: mean level over the harmonics ([theory](theory.md#9-derived-quantities)); `-L` linear average, `-H` use the lower harmonics instead |
| `imp2adm file.imp` | admittance $Y = 1/Z$ |
| `imp2corr [-a] file.imp` | auto-correlation of the spectrum; `-a` of the admittance |
| `imp2impls [-d] [-f] file.imp` | impulse response by inverse FFT; `-d` its derivative, `-f` skip the 33 header lines of a FRARSIS `.frsp` file |
| `impls2imp file` | back from an impulse response to an impedance |

```console
$ imp2drsp test.imp
$ imp2adm test.imp
$ imp2corr test.imp
$ imp2impls test.imp
$ imp2impls -d test.imp
$ impls2imp test_impls.csv
```

```text
time,response
0.0000000000E+00,5.4347630577E+05
2.5000000000E-04,1.0365405603E+05
```

### `resppeak` — peaks of an ARSIS `.resp` file

```text
resppeak [-n] [-f points] [-o out] file.resp
```

Peak search for the response files of the old ARSIS measurement system (no
fit of the table data).  *Not covered by the regression tests* (no `.resp`
sample is available).

### `blow` — synthesis of a played tone

```text
blow [options] impulse.csv
```

Convolve the impulse response of [`imp2impls`](#other-impedance-tools) with a
lip-reed model and write the resulting sound as a 16-bit WAV file (default:
the input name with `.wav`).  `blow` models the lip as a resonating oscillator
(`-Y` makes its spring nonlinear; `-P` blowing pressure in Pa, `-H/-D/-W` lip dimensions, `-C` cup
diameter, `-n` viscosity, `-Q`, `-s/-p` start/end lip frequency, `-a` attack
time, `-t` duration, `-S` amplitude limit factor, `-A` spring angle, `-g` rest
opening of the lip in mm (split by `-A`), `-F`/`-T` target frequency and tolerance, `-N` convolution length in samples,
default the whole impulse response).  `-o` names the output file.  `blow -h`
prints all options.

The sample rate of the sound is that of the impulse response, which is **twice
the highest frequency** that `calcimp` computed.  The default `calcimp` range
(0–2000 Hz) therefore gives 4000 Hz, too low to listen to; the programs warn
below 8000 Hz.  For listening, compute the impedance up to 22050 Hz (44100 Hz)
or 24000 Hz (48000 Hz):

```sh
calcimp -m 22050 samplehorn.men               # samplehorn.imp, 0-22050 Hz
imp2impls samplehorn.imp > horn_impls.csv     # impulse response, dt = 1/44100 s
blow -t 1 -o horn.wav horn_impls.csv          # 1 s of sound at 44100 Hz
```

Above a few kHz the plane-wave model of `calcimp` is less accurate in the wide
part of a bell, so treat the highest harmonics as approximate.

`-s` (and `-p`) set the **resonance frequency of the lip**, not the note.  The
lip of `blow` moves in two directions, whose springs share the stiffness of
`-s` according to `-A` (front-back $k\cos A$, vertical $k\sin A$, the mass is
common, so their resonances are $f_s\sqrt{\cos A}$ and $f_s\sqrt{\sin A}$):

* front-back (outward): the blowing pressure $P$ against the mouthpiece
  pressure $p$ pushes the lip open ($W H (P-p)$).  The spring pulls back to
  the rest opening $g\cos A$.  Such a valve sounds **above** its own
  resonance;
* vertical (shutter): the jet through the aperture has the Bernoulli pressure
  $P - \rho v^2/2 = p$, the mouth side of the lip has $P$, so the force
  $-W D (P-p)$ closes the lips more when the pressure difference, and the
  speed of the jet, grows.  The spring pulls back to the rest opening $g\sin A$.
  This motion sounds **below** its own resonance.

The rest opening `-g` (default 0.5 mm) is one aperture, split by the spring
angle: $g\cos A$ front-back and $g\sin A$ vertical.  `-A 0` is the
one-degree-of-freedom outward-striking lip with an opening $g$ at rest, as in
the literature, and `-A 90` a shutter alone.  Up to 1.7.1 `-g` was the opening
of the vertical motion only (the front-back motion was closed at rest), so the
numbers below and in [evaluation](evaluation.md), which were calculated
then, change with this version.

With the defaults (`-A 45 -g 0.5`) the low register is dominated by the
outward motion, because the closing force exceeds the rest opening: set the
lip about 20-25 % below the resonance to be sounded (a horn resonance at
235 Hz sounds within about ±50 cents for a lip of 176-188 Hz).  In the high
register the lips act as a shutter: use a larger angle and set the lip above
the note; for example the 8th resonance of a Bb horn at 469.8 Hz sounds within
about ±20 cents with `-A 70 -g 1.5 -s 560`…`600` or `-A 75 -g 1 -s 600`.
Some combinations (large `-g`, `-A` near 90) give a high, non-physical squeal
around 1-1.5 kHz.  A slow sweep from `-s` to `-p` shows which lip frequencies
lock to which resonance.  Without `-p` the lip frequency stays at `-s`
(up to 1.6.0 `-p` defaulted to 440 Hz, so the lip moved towards 440 Hz).

`-F f` chooses the lip parameters for a target frequency: short trials over
`-A` 45/60/70/75, `-g` 0.5/1/1.5 mm and a lip from 0.6 to 1.4 times `f`, then
the full sound with the nearest candidates until one stays steady within `-T`
cents (default 30).  `-A` or `-g` given on the command line are kept fixed.
It prints the parameters and the frequency of the sound; when nothing sounds,
it writes no file and exits with status 1 (the lip model or the parameters
cannot make that note).  At 44100 Hz a search takes a few seconds, e.g.
`blow -F 469.8 -t 1 horn.csv` found `-A 60 -g 1.5 -s 549.7` (−2 cents) for the
8th resonance of a Bb horn.

`-R P2` sweeps the mouth pressure linearly from `-P` up to `P2` in the first
half of `-t` and back down in the second half (a crescendo and decrescendo;
`-a` is then ignored).  See [evaluation](evaluation.md) for how such sweeps
measure the dynamic range of a note and the switching between partials
(the pressure going up to the next one and coming back).

`-K file` takes the mouth pressure from a file of `t,P` rows (linear between
rows, constant after the last; it overrides `-P`, `-R` and `-a`).  `-L f`
holds the sounding frequency at `f`, as a player listening: every 20 ms the
pitch of the last 40 ms is measured and the lip frequency (starting at `-s`)
is corrected toward it, by at most 2 % at a time; nothing is corrected when
the sound is silent or more than 150 cents away (another partial).  A
negative `-L` only measures.  `-j g|Q|H` corrects that parameter instead of
the lip frequency (`-j s`, the default).  `-l log` writes
`t,P,flip,f,cents,prms,par` for every measurement (`par`: the value of the
`-j` parameter).

```sh
printf '0,1150\n3,1150\n43,4000\n' > ramp.csv
blow -A 60 -g 1 -K ramp.csv -s 387.8 -L 341.8 -l hold.csv -t 43 -o hold.wav horn.csv
```

`-M P1,P2,...` writes a blowing map instead of a sound: for each mouth
pressure and each lip frequency from `-s` to `-p` in `-c` cent steps (default
10) the sound is calculated for `-t` seconds (1-1.5 s is needed to settle).
One line `P,flip,f,n,cents,prms,gain` per point: the frequency when the
second half is steady (empty otherwise), the nearest resonance of the
impulse response, the distance from it in cents, the rms pressure of the
second half and `gain = prms/P`, how well the bore turns the mouth pressure
into sound.  Then a summary per pressure and resonance, starting with `#`:
`count` lip frequencies sounded this resonance (`lip_width` = count × step in
cents, the playable range of the lip), `cents_lo`..`cents_hi` (`width`) the
pitch range over the longest unbroken run of lip frequencies (how far the
note can be bent at this pressure) and the largest and mean gain.  It takes
about 0.06 s per point (1.5 s of sound at 44100 Hz); `lipstab` shows where to look.

```sh
calcimp -m 22050 samplehorn.men && imp2impls samplehorn.imp > horn.csv
blow -M 1500 -A 60 -g 1 -s 231 -p 320 -c 300 -t 1 horn.csv
```

```console
$ blow -t 0.05 -o out.wav test_impls.csv
$ blow -t 0.05 test_impls.csv
```

### `lipstab` — how easily each resonance sounds (linear stability)

`lipstab` linearizes the lip model of `blow` around its static state at the
mouth pressure P and finds, for each resonance of the input impedance, where a
small oscillation starts to grow: the loop gain Z·Y/Cs (Y: the small-signal
flow admittance of the lips) reaches 1 with zero phase.  Each resonance is
searched only between the midpoints to its neighbours, so every resonance has
its own threshold, whichever wins.  It takes seconds instead of the minutes
of a `blow` search.

The lip frequency is swept from `-s` to `-p` in `-c` cent steps.  One line per
lip frequency and resonance, `flip,n,fres,Pth,fosc,cents,win`: the threshold
mouth pressure (Pa), the frequency at the threshold, its distance from the
resonance in cents and 1 when this resonance has the lowest threshold.  Then
one summary line per resonance, starting with `#`:

| column | meaning |
|---|---|
| `Pth_min`, `flip_at_min` | lowest threshold and the lip frequency there: the lower, the easier the note speaks; above this mouth pressure the resonance can sound |
| `cents_lo`, `cents_hi`, `width` | the pitch (cents from the resonance) over the lip frequencies where this resonance has the lowest threshold of all, i.e. where it wins: the range over which the note can be bent |
| `sensitivity` | d(log fosc)/d(log flip) in that range: how much the pitch follows the lips |
| `lip_width` | the width of that range of lip frequencies in cents: how precisely the lips must be set |

Resonances with a threshold above `-P` (default 3000 Pa) are left out.
Compared with `blow -M` on a Bb horn (`-A 60 -g 1`), the thresholds tell
which resonances sound at a pressure (the 5th from 601 Pa, the 7th from
934 Pa, the 9th from 1322 Pa, the 10th from 1733 Pa; `blow -M` found them at
700, 1000, 1500 and 2000 Pa), and the upper end of the range agrees within
about 20 cents.  The lower end fits the middle resonances (6th: −84 cents,
`blow -M` −62 to −74), but for the low resonances it is too low: at higher
pressure `blow` moves to a higher resonance, which the linear analysis
cannot see.

The lip options `-H -D -W -C -n -Q -A -g` and their defaults are those of
`blow`.  `-r rate` uses the time stepping of `blow` at that sample rate
(backward-difference lip equation and one-sample delay), which raises the
threshold by about 10 % at 44100 Hz; with `-r 44100` the threshold and the
frequency agree with `blow` to a few percent (Bb horn, 5th resonance:
623.6 Pa and 284 Hz, `blow` with a fixed lip starts between 610 and 640 Pa
at 291 Hz).  `fosc` is the frequency at the threshold; above it the sound
can move, also to another resonance.

```console
$ lipstab -A 60 -g 1 -s 150 -p 600 -c 20 samplehorn.imp
```

### `sfft`, `formant`, `wavread` — analysis of sound files

```text
sfft    [-V] [-c channel] [-n frame] [-o out.csv] file.wav
formant [-c channel] -f freq [-m maxfreq] [-r] [-o out.csv] file.wav
wavread file.wav
```

* `sfft` — short-time FFT; writes the level in dB (one column per frame of
  `-n` samples, default 2048) to `NAME_sfft0.csv` (`0` = channel).
* `formant` — FFT with a Hann window and a search for the harmonic peaks of
  the fundamental `-f`; writes `NAME_fmnt0.csv`.
* `wavread` — dumps the samples as `index,value`.

The input may be a WAV or an AIFF file (16-bit PCM, see
[file formats](file-formats.md#sound-files)); the format is detected from the
contents.  `NAME` is the input name without its extension.

```console
$ wavread tone.wav
$ sfft tone.wav
$ formant -f 440 -m 1500 tone.wav
$ wavread tone.aiff
```

```text
No.,frq,dB
1,440.429688,-27.552772
2,879.882812,-33.220648
O.A.,,-26.510798
```

`sample/tone.wav` (and the same samples as `tone.aiff`) is a 440 Hz tone with
two harmonics, see [samples](samples.md).

## Mensur utilities

| tool | purpose |
|------|---------|
| `menlen file.men` | total length in mm |
| `menvol [-t thickness] file.men` | volume of the shell in mm³ (wall thickness as normal offset, default 0.5 mm) |
| `men2xy [-n] [-s] [-p step] file.men` | mensur → XY (distance, diameter); `-s` adds the diameter steps, `-p` splits long elements |
| `xy2men [-n] [file.xy]` | XY → mensur (standard input if no file) |
| `reversemen [-n] file.men` | reverse the direction |
| `zmen2men file` | resolve an [extended mensur](zmensur.md) into a plain one |
| `righthand [-n] [-L length] file.xy` / `-r` | add the correction for a hand in the bell (the XY data run from the bell towards the mouthpiece; `-L` hand insertion depth, default 220 mm); `-r` prints the hand model `x,section,diameter` instead |

```console
$ menlen dansa.men
$ menvol dansa.men
$ men2xy dansa.men
$ men2xy -s dansa.men
$ xy2men test.xy
$ xy2men -n test.xy
$ reversemen dansa.men
$ zmen2men dansa.men
$ righthand -r
```

```text
dansa test
0.000000,10.000000,
5.000000,12.000000,here is a comment
15.000000,10.000000,
```

## XY utilities

| tool | purpose |
|------|---------|
| `reslice (-p pitch \| -x xfile) [-n] file.xy` | re-sample at a fixed pitch (linear), or at the x values of `xfile` |
| `intrplte [-p pitch \| -x xfile] [-d 1\|2] [-n] [file.xy]` | the same with GSL interpolation; `-d` prints the 1st or 2nd derivative |
| `smoothing [-n pts] file.xy` | FFT smoothing with a band width of 2·pts+1 (default pts = 10) |
| `xysort file.xy` | order points by nearest neighbour starting from the first |

```console
$ reslice -p 5 test.xy
$ reslice -x test.xy test.xy
$ intrplte test.xy
$ smoothing -n 3 test.xy
$ smoothing test.xy
$ xysort test.xy
```

## Programs that are built but not installed

`make` also builds small programs used for development and experiments:
`testcdiv`, `specfun_test`, `funcptr`,
`wnlr`, `radimp`, `test_imp`, `wavread`,
`notetest` and `polyfittest`.  They are not part of the supported tool set.
