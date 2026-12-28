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
| How easily notes speak (`lipstab`, `blow`) | [evaluation](docs/en/evaluation.md) | [発音のしやすさの評価](docs/ja/evaluation.md) |
| Lip models compared with the 1-DOF outward lip | [lip models](docs/en/lip-models.md) | [唇モデルの比較](docs/ja/lip-models.md) |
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

> GitHub Actions builds windimp and runs `make check` on Windows (MSYS2
> UCRT64) for every pull request, as on Linux and macOS (`.github/workflows/ci.yml`).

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

> GitHub Actions builds windimp and runs `make check` on macOS (Apple
> Silicon, `macos-latest`) for every pull request; no platform-specific setting is needed.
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

The current version is windimp 1.7.1. See [CHANGELOG.md](CHANGELOG.md) for the release history and [src/ChangeLog](src/ChangeLog) for the details.

## License

MIT License (see [LICENSE](LICENSE)), Copyright (c) 1998-2026 Yoshinobu Ishizaki.

Binaries that link the GPL libraries GSL and FFTW3 must be distributed under the
GPL: see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Developed with the assistance of [Claude Code](https://claude.com/claude-code) (Anthropic).
