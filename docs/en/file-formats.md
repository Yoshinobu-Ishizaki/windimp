# File formats

[日本語](../ja/file-formats.md) · [Docs index](../../README.md#documentation)

All formats are plain text, comma separated, one record per line.  Every
example below can be found in [`sample/`](../../sample/); see
[samples](samples.md) for where each file comes from.

Common rules (implemented in `src/kutils.c`):

* The comment character is `%`.  Everything from `%` to the end of the line
  is ignored.
* Fields are separated by commas (white space is **not** a separator).
* Line ends may be LF, CR or CRLF (mixed files are fine).
* Source files and the tool messages are UTF-8.  Data files may contain any
  byte sequence in comment fields (for example Shift-JIS, as in
  `sample/samplehorn.men`); it is passed through untouched.

## `.men` — mensur (bore profile)

```text
dansa test
10,10,5
12,12,10,here is a comment
10,10,20,
12,12,1000,long straight tube
12,0,0
```

* Line 1 is a free-form title; it is never parsed as data.
* Each following row is `df,db,r[,comment]` in **millimetres**:
  `df` is the diameter at the input (mouthpiece) side of the segment, `db` the
  diameter at its output (bell) side, `r` the segment length.
  `df = db` is a cylinder, otherwise a cone.
* The last row is the terminator `d,0,0`.  Its `d` is the diameter of the open
  end that radiates (see [theory](theory.md#5-radiation-impedance-at-the-open-end));
  `0,0,0` means a closed end.
* A diameter step between two rows (`db` of one row ≠ `df` of the next) is
  allowed.

The same syntax is read by `calcimp`, `calcspd`, `men2xy`, `menlen`, `menvol`,
`reversemen` and `zmen2men`.  All of them use the
parser of the [extended mensur format](zmensur.md), which also accepts
variables, tone holes and branches.

## `.xy` — point list

```text
test
0,10,
10,20,
30,24.48
```

* Line 1 is a comment (title) unless the tool is run with `-n`.
* Rows are `x,y[,comment]`.  In a mensur converted by `men2xy`, `x` is the
  distance from the input end and `y` the diameter.

## `.imp` — input impedance (`calcimp`)

```text
freq,imp.real,imp.imag,mag
0.000000,0.0000000000E+00,0.0000000000E+00,0.0000000000E+00
2.500000,2.0032400420E+00,1.5910469949E+01,2.4101967034E+01
```

Frequency in Hz; real and imaginary part of the acoustic impedance density in
Pa·s/m; `mag` in dB, $20\log_{10}|Z|$.  The same four-column layout is used for
the outputs of `imp2adm`, `imp2corr` and `impls2imp`, and for the transfer
ratio written by `calcimp -O`.

## `.res` — peak table (`imppeak`)

```text
peaks of test.imp
%No,NOTE,HEIKINRITU,FRQ,CENT,dB
1,Eb,155.563492,83.066620,-1086.195323,77.472913
```

`No` is the peak number, `NOTE` the note name of the corresponding partial of
the estimated base pitch, `HEIKINRITU` ("equal temperament") its frequency in
Hz, `FRQ` the fitted peak frequency, `CENT` the deviation in cents and `dB`
the peak level.  `calcspd -r file.res` reads the `FRQ` column from such a file.

## `.spd` — pressure distribution (`calcspd`)

```text
SPD created from dansa.men
% 1FRQ(440.000000),
-33.979400,
-33.937393,
```

A title line, a header with one column per frequency, then one row per
position along the bore, starting at the input end (spacing `-p`, default
1 mm), with the sound pressure level $20\log_{10}|p|$ in dB re 1 Pa; the
pressure at the input end is fixed to 0.02 Pa (60 dB SPL), so the first row
reads $-33.98$ dB.

## Impulse response (`imp2impls`)

```text
time,response
0.0000000000E+00,1.3586907644E+06
2.5000000000E-04,2.5913514007E+05
```

Time in seconds and the real response $h(t)$ (Pa·s/m per second, so that
$p(t) = \int h(\tau)\,v(t-\tau)\,d\tau$ for the particle velocity $v$ at the
input).  `blow` and `sblow` read this file; `impls2imp` transforms it back to
the same impedance.  Files made before 1.4.0 are smaller by the frequency step
of `calcimp` (2.5 with the default `-s`).

## Sound files

`blow`, `sblow` and the other synthesis programs write **WAV** (RIFF, 16-bit
PCM, little endian); the sample rate is $1/\Delta t$ of the impulse response,
rounded to an integer Hz, and the parameters of the run are stored as a
comment (`LIST`/`INFO`/`ICMT` chunk).  `sfft`, `formant` and `wavread` read
**WAV** (PCM or extensible PCM) and **AIFF** (also AIFC with compression
`NONE` or `sowt`), always 16-bit; the format is detected from the first bytes,
not from the file name.

## Other outputs

* `imp2drsp`: `freq,drsp,dummy` (driver's response in dB).
* `sfft`: a CSV with a short header (`channel`, `rate`, `frames`) and then one
  row per frequency bin and one column per time frame, in dB.
* `formant`: `No.,frq,dB` with one row per harmonic peak and a final `O.A.`
  row (overall level).
* `righthand -r`: `x,section,diameter` of the player's hand model.
