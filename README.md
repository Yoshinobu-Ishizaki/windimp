# windimp

[日本語](README.ja.md)

windimp is a collection of command-line programs for the **acoustics of wind
instruments**.  It computes the input impedance and the pressure distribution
of a bore from its profile (the *mensur*), finds the resonance peaks, and turns
impedance curves into impulse responses and played sounds.  Linux, Windows
(MSYS2/MinGW-w64) and macOS are supported.

windimp continues the acoustic part of the author's older tool set *kanutils*
(1998–2026): the program names (`calcimp`, `imppeak`, …) are unchanged, so
existing scripts keep working.  The CAD and 3-D
drawing tools of kanutils (`law`, `wrap`, `wappen`, `dxf2rtx`, `r3drot`, …)
are not part of windimp.

```console
$ calcimp dansa.men
$ imppeak -o peak.res test.imp
$ calcimp samplehorn.men
```

* **Acoustics** — `calcimp` (input impedance, branches, tone holes, valves),
  `calcspd`, `imppeak`, `imp2drsp`, `imp2impls`, `blow`, `sfft`, …
* **Mensur tools** — `menlen`, `menvol`, `men2xy`, `xy2men`, `reversemen`, …
* **XY utilities** — `reslice`, `intrplte`, `smoothing`, `xysort`

## Documentation

English: [`docs/en`](docs/en/) · 日本語: [`docs/ja`](docs/ja/)

| topic | English | 日本語 |
|-------|---------|--------|
| Tool reference | [tools](docs/en/tools.md) | [ツール一覧](docs/ja/tools.md) |
| File formats (`.men`, `.xy`, `.imp`, `.res`, `.spd`, …) | [file formats](docs/en/file-formats.md) | [ファイル形式](docs/ja/file-formats.md) |
| Extended mensur (variables, tone holes, valves) | [zmensur](docs/en/zmensur.md) | [拡張メンズール](docs/ja/zmensur.md) |
| Theory and equations | [theory](docs/en/theory.md) | [理論](docs/ja/theory.md) |
| Sample data | [samples](docs/en/samples.md) | [サンプルデータ](docs/ja/samples.md) |
| Regression tests | [testing](docs/en/testing.md) | [テスト](docs/ja/testing.md) |

The documents use LaTeX math (`$...$`); they render on GitHub and in the VS Code
extension *Markdown Preview Enhanced*.

## Build and install

Requirements: a C compiler, GNU autotools, and the libraries

* [GSL](http://www.gnu.org/software/gsl/) ≥ 1.11
* [FFTW3](http://www.fftw.org/)
* [GLib 2](http://www.gtk.org/) ≥ 2.12

### Ubuntu / Debian

```sh
sudo apt update
sudo apt install -y build-essential automake autoconf pkg-config \
     libglib2.0-dev libgsl-dev libfftw3-dev python3

cd src
aclocal && autoheader && automake --add-missing && autoconf
./configure
make
make check          # optional: run the regression tests
sudo make install   # installs into /usr/local/bin
```

`./configure --help` lists the options:

| option | effect |
|--------|--------|
| `--enable-sjis` | make programs print Shift-JIS (for Windows consoles); sources are UTF-8 |
| `CFLAGS=...` | compiler flags (default `-g -O2`; `-Wall` is always added) |

### Windows (MSYS2 + MinGW-w64)

Install <https://www.msys2.org/>, start the *MSYS2 UCRT64* terminal and run

```sh
pacman -Syuu
pacman -S mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-autotools \
          mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-glib2 \
          mingw-w64-ucrt-x86_64-gsl mingw-w64-ucrt-x86_64-fftw \
          mingw-w64-ucrt-x86_64-python
```

(`python` is only needed for `make check`.)

then follow the Ubuntu steps above.  `make bin` copies the
executables into `src/windimp_bin`, which can be moved anywhere.

> The Windows build was **not** re-tested after the latest cleanup of the
> build files; it was only built and tested with GCC on Linux.

### macOS

Install the Xcode Command Line Tools (the C compiler) and the libraries with
[Homebrew](https://brew.sh/), then build as on Linux:

```sh
xcode-select --install
brew install automake autoconf pkg-config glib gsl fftw

cd src
aclocal && autoheader && automake --add-missing && autoconf
./configure --prefix="$HOME/.local"   # or the default /usr/local with sudo make install
make
make check
make install
```

> windimp has **not** been built on macOS yet.  The predecessor kanutils 1.7
> was built there (October 2025) with a linker workaround for cephes-lib;
> cephes-lib is no longer used, so no platform-specific setting is needed.
> On Apple Silicon `long double` has the precision of `double`, so the Struve
> function $H_1$ is accurate to about $10^{-9}$ instead of $10^{-11}$ (see
> `src/specfun.c`); `make check` allows for that.

### Docker

```sh
docker build -t windimp .
docker run -it windimp
```

The image builds windimp from the source tree (no network
access to private repositories, no token), runs `make check`, and installs the
programs into `/usr/local/bin`.

On Windows, Docker needs WSL2: enable *Windows Subsystem for Linux* and
*Virtual Machine Platform*, run `wsl --install -d ubuntu`, install Docker in
the Ubuntu distribution
(<https://docs.docker.com/engine/install/ubuntu/>), start it with
`sudo service docker start` and add yourself to the `docker` group
(`sudo usermod -aG docker <user>`).  If Docker does not start, switch to the
legacy iptables:

```sh
sudo update-alternatives --set iptables /usr/sbin/iptables-legacy
sudo update-alternatives --set ip6tables /usr/sbin/ip6tables-legacy
```

## Try it

```sh
cp -r sample /tmp/work && cd /tmp/work
calcimp dansa.men            # writes dansa.imp (801 rows, 0–2000 Hz)
imppeak dansa.imp            # writes dansa.res with the resonance peaks
calcspd -f 440 dansa.men     # pressure along the bore at 440 Hz

# a played tone: compute the impedance up to 22050 Hz for a 44100 Hz sound
calcimp -m 22050 samplehorn.men
imp2impls samplehorn.imp > horn_impls.csv
blow -t 1 -o horn.wav horn_impls.csv
```

## Repository layout

| path | content |
|------|---------|
| `src/` | C sources, `configure.ac`, `Makefile.am` |
| `sample/` | input data and example results, see [samples](docs/en/samples.md) |
| `tests/` | regression tests (`make check`), see [testing](docs/en/testing.md) |
| `docs/` | documentation (English and Japanese) |
| `Dockerfile` | container build |

## Version

* windimp 1.6.0 (2026-12-14): `blow -F f` searches the lip parameters (`-A`, `-g`, `-s`) that sound steadily at the target frequency `f` (within `-T` cents, default 30) and exits with status 1 when none does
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

See [src/ChangeLog](src/ChangeLog) for the details.

## License

MIT License (see [LICENSE](LICENSE)), Copyright (c) 1998-2026 Yoshinobu Ishizaki.

Binaries that link the GPL libraries GSL and FFTW3 must be distributed under the
GPL: see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
