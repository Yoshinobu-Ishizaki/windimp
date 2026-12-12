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

* [cephes math library](http://sal.linet.gr.jp/) (a build-friendly copy is bundled as `cephes-lib.zip`, upstream:
  <https://github.com/Yoshinobu-Ishizaki/cephes-lib>)
* [GSL](http://www.gnu.org/software/gsl/) ≥ 1.11
* [FFTW3](http://www.fftw.org/)
* [GLib 2](http://www.gtk.org/) ≥ 2.12

### Ubuntu / Debian

```sh
sudo apt update
sudo apt install -y build-essential automake autoconf pkg-config \
     libglib2.0-dev libgsl-dev libfftw3-dev python3 unzip

# 1. cephes-lib (from the bundled archive)
unzip cephes-lib.zip -d ..                  # creates ../cephes-lib
(cd ../cephes-lib && aclocal && automake --add-missing && autoconf \
   && ./configure && make)

# 2. windimp
cd src
aclocal && autoheader && automake --add-missing && autoconf
CEPHES_PATH=$(cd ../../cephes-lib && pwd) ./configure
make
make check          # optional: run the regression tests
sudo make install   # installs into /usr/local/bin
```

`./configure --help` lists the options:

| option | effect |
|--------|--------|
| `CEPHES_PATH=dir` or `--with-cephes=dir` | where the compiled cephes-lib is |
| `--enable-sjis` | make programs print Shift-JIS (for Windows consoles); sources are UTF-8 |
| `CFLAGS=...` | compiler flags (default `-g -O2`; `-Wall` is always added) |

### Windows (MSYS2 + MinGW-w64)

Install <https://www.msys2.org/>, start the *MSYS2 MINGW64* terminal and run

```sh
pacman -Syuu
pacman -S mingw-w64-x86_64-toolchain mingw-w64-x86_64-autotools \
          mingw-w64-x86_64-glib2 mingw-w64-x86_64-gsl mingw-w64-x86_64-fftw
```

then follow the Ubuntu steps above (cephes-lib first).  `make bin` copies the
executables into `src/windimp_bin`, which can be moved anywhere.

> The Windows build was **not** re-tested after the latest cleanup of the
> build files; it was only built and tested with GCC on Linux.

### macOS

Tested by the maintainer with Homebrew (kanutils 1.7, "MacOS compilation is OK", before the
build files were cleaned up in kanutils 1.8.0; **not re-tested since**):

```sh
brew install automake autoconf pkg-config glib gsl fftw
```

Then follow the Ubuntu steps above (cephes-lib first).  `configure.ac` detects
Darwin (`OS_DARWIN` conditional and define) for platform-specific settings.

### Docker

```sh
docker build -t windimp .
docker run -it windimp
```

The image builds cephes-lib and windimp from the source tree (no network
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
```

## Repository layout

| path | content |
|------|---------|
| `src/` | C sources, `configure.ac`, `Makefile.am` |
| `sample/` | input data and example results, see [samples](docs/en/samples.md) |
| `tests/` | regression tests (`make check`), see [testing](docs/en/testing.md) |
| `docs/` | documentation (English and Japanese) |
| `cephes-lib.zip` | bundled cephes math library |
| `Dockerfile` | container build |

## Version

* windimp 1.0.0 (2026-12-12): first release as windimp, based on kanutils 1.8.0; the CAD and 3-D tools were removed, the sample data are made-up bores only

Earlier versions were named kanutils:

* 1.8.0 (2026-10-10): bug fixes (uninitialised memory, out-of-bounds, hangs), regression tests, English/Japanese documentation, `mensur.c` merged into `zmensur.c`
* 1.7.0 (2025-10-21): FFTW3 support and Windows compilation fixes
* 1.6.2 (2013-09-19): new mensur dividing

See [src/ChangeLog](src/ChangeLog) for the details.

## License

MIT License (see [LICENSE](LICENSE)), Copyright (c) 1998-2026 Yoshinobu Ishizaki.

`src/aiff.c` (Apple code) and `cephes-lib.zip` (Cephes) keep their own terms, and
binaries that link the GPL libraries GSL and FFTW3 must be distributed under the
GPL: see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
