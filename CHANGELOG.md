# Changelog

* Unreleased: `imp2impls` makes the response causal (the part before t = 0 that the inverse FFT wraps to the end, which echoed sharp transients in `blow` every response length, is moved to t = 0); `sblow` and the experimental programs `tblow`, `snps`, `bernoulli` and `vergezrodet` (older lip models than `blow`, not installed) are removed; they remain in the history up to v1.7.1; `blow -R` sweeps the mouth pressure up and down; `blow -K` takes the mouth pressure from a file and `blow -L` holds the pitch by correcting the lip frequency or, with `-j`, another lip parameter (`-l` logs it); [evaluation](docs/en/evaluation.md) of how easily notes speak, with model202611 and its scripts in `sample/model202611`
* windimp 1.7.1 (2026-12-13): `blow` convolves with the impulse response by partitioned FFT convolution, about 20 times faster with the same sound (`blow -F` takes seconds instead of minutes, `blow -M` about 0.06 s per point)
* windimp 1.7.0 (2026-12-13): new `lipstab`: linear stability of the `blow` lip model, the threshold mouth pressure, the bend range and the pitch sensitivity for each resonance, in seconds; `blow -M P1,P2,...` writes a blowing map (sounding frequency, resonance and gain prms/P over mouth pressure and lip frequency) instead of a sound; `blow -p` defaults to `-s` (a fixed lip; it was 440 Hz, so the lip moved); the synthesis programs no longer write a log of every time step
* windimp 1.6.0 (2026-12-13): `blow -F f` searches the lip parameters (`-A`, `-g`, `-s`) that sound steadily at the target frequency `f` (within `-T` cents, default 30) and exits with status 1 when none does
* windimp 1.5.0 (2026-12-13): the vertical (shutter) motion of the lip in `blow` is driven by the Bernoulli pressure of the jet, $-WD(P-p)$, around a rest opening (new option `-g`, default 0.5 mm); the high register can now sound at the resonances (the 8th resonance of a Bb horn within about ±20 cents)
* windimp 1.4.0 (2026-12-13): `imp2impls` writes the impulse response with its correct size (it was smaller by the `calcimp` frequency step, which weakened the bore in `blow` and the other synthesis programs) and `impls2imp` returns the original impedance (it gave twice the value); the synthesis programs convolve with the whole impulse response by default (`-N`/`-n` 2048 covered only 46 ms at 44100 Hz and read past a shorter response); documented that `-s` is the lip frequency, about 20-25 % below the note
* windimp 1.3.1 (2026-12-13): fixed a zero-length cell that short-circuited the bore where two branches start at the same point (wrong `calcimp` impedance, `-inf`/`nan` in `calcspd`); segment slicing no longer depends on fused multiply-add; error exits return 255 also on Windows; CI on Linux, macOS and Windows (MSYS2 UCRT64)
* windimp 1.3.0 (2026-12-12): the synthesis programs warn when the sample rate is below 8000 Hz; documented that the rate is twice the highest `calcimp` frequency (`calcimp -m 22050` for 44100 Hz)
* windimp 1.2.0 (2026-12-12): sound output is WAV instead of AIFF (`blow`, `sblow`, …); `sfft`, `formant` and `wavread` (formerly `aiffread`) read WAV and AIFF; the Apple-copyrighted `aiff.c` is gone, so all sources are MIT licensed; sound files are opened in binary mode (needed on Windows)
* windimp 1.1.0 (2026-12-12): no cephes-lib any more (`./configure && make`; Struve function H1 implemented in `specfun.c`, Bessel J1 from GSL); `blow` read an uninitialised pressure in its first step; positive clipping of the AIFF writers fixed
* windimp 1.0.0 (2026-12-12): first release as windimp, based on kanutils 1.8.0; the CAD and 3-D tools were removed, the sample data are made-up bores only

Earlier versions were named kanutils:

* 1.8.0 (2026-10-10): bug fixes (uninitialised memory, out-of-bounds, hangs), regression tests, English/Japanese documentation, `mensur.c` merged into `zmensur.c`
* 1.7.0 (2025-10-21): FFTW3 support and Windows compilation fixes
* 1.6.2 (2013-09-19): new mensur dividing

Details: [src/ChangeLog](src/ChangeLog).
