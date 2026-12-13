# TODO — remaining work

Open items after version 1.6.0.
The original author's wish list is in [src/TODO](src/TODO); its open entries are repeated below.

## Must check before release


- [ ] **Windows / MinGW build.** Untested. `-D__STRICT_ANSI__` and `--allow-multiple-definition` were removed; build with MSYS2 (README steps), run `make check`, and fix what breaks. Re-test `--enable-sjis` there (only checked on Linux with GCC).
- [ ] **Sanitizer re-run.** ASan/UBSan and `-ftrivial-auto-var-init=pattern` + `MALLOC_PERTURB_` were last run before the unused-variable cleanup and the sample regeneration (recipes in [docs/en/testing.md](docs/en/testing.md)).

## Playing evaluation (blow, lipstab)

- [ ] **Two-stage lip adjustment.** Check whether the strong parameters (`-A`, `-n` with `-Q`, `-W`, lip frequency; [evaluation 3.1](docs/en/evaluation.md)) can select the partial and then be held, while the medium ones (`-g`, `-Q`, `-H`, mouth pressure) correct the pitch within it (e.g. bring f' to 0 cents over a crescendo).
- [ ] **Document how to use the lip parameters** of `blow`/`lipstab` (a separate page): what each does physically, which select the partial and which tune the pitch, typical values per register, and recipes.
- [ ] Playable region in the lip frequency × mouth pressure plane (the range of 3.0 for every lip frequency) and its area as a measure; a 3-D map lip frequency × pressure → sounding frequency.
- [ ] A lip nonlinearity (`-Y`, contact) that could give hysteresis within a partial, to compare with playing experience.
- [ ] Compare the measures with instruments whose playing qualities are known.

## Untested tools

- [ ] **`resppeak`**: needs an ARSIS `.resp` sample and a test. The `abs()` → `fabs()` change (outlier rejection threshold of 10) is unverified.
- [ ] Development-only programs built by `make` (`funcptr`, `wnlr`, …) have no tests.

## Robustness bugs seen but not fixed

- [ ] `imp2drsp`, `imp2corr`, `imp2adm`, `imp2impls` call `atof(strtok(NULL, ","))`; a data line without a comma crashes. They also advance their counters on blank lines. (The `blow` family was already guarded.)
- [ ] `formant`: the peak search window `psp[id±haba]` is not bounds-checked against the spectrum length.
- [ ] `imp2impls`: `fft` buffer is allocated and never used or freed.
- [ ] `calcspd` / `get_pressure_dist()`: `uo` uses `+m21*pi` where the inverse matrix needs `-m21*pi` (the value is unused, so no effect now).
- [ ] `read_mensur()` for a file without terminator row (`d,0,0`) silently drops the last row; consider a warning.
- [ ] Remaining `exit()` calls in library code (`read_mensur`) make the functions unusable as a library.

## Warnings still reported by `-Wall -O2`

- [ ] `-Wunused-but-set-variable` (10 places): remove the variable together with its assignments.
- [ ] `-Wmaybe-uninitialized` (about 60): mostly `sscanf`-style `x,y` in `blow`; initialise at declaration.
- [ ] `-Wunused-result` for `fread` (`zmensur.c`), `-Wstringop-truncation` (`sfft.c`, `formant.c`), `-Wformat-security` leftovers.
- [ ] Orphan comments left behind where a variable declaration was removed (`/* ... */` alone on a line in a declaration block).
- [ ] Try `-Wextra`.

## Build and packaging

- [ ] `make dist`: `EXTRA_DIST` names `sample` and `tosjis.sh` relative to `src/`, but they live in `../sample` and do not exist; `../tests`, `../docs` and the README files are not distributed.
- [ ] `autoreconf -fi` overwrites the tracked `src/INSTALL`; the documented command sequence avoids it, but consider untracking the generated files (`INSTALL`, `COPYING`).
- [ ] Optionally add CI (GitHub Actions) that builds on Ubuntu and runs `make check`, and a Docker image tag with MSYS2.

## Samples and documentation

- [ ] `sample/test.spd` is in an older format (see [samples](docs/en/samples.md)); regenerate or drop it.
- [ ] `imp2adm -h` advertises `-a`, which does not exist.
- [ ] `docs/`: add worked examples for `blow` (needs a listening check) and `righthand` with a real bell profile.
- [ ] Review the Japanese pages with a native reader (written in the style of the `techdoc` conventions).

## Carried over from the original `src/TODO`

The completed entries of `src/TODO` are marked there; these open ones were moved here.

- [ ] **Pressure distribution over all branches** (2013): `calcspd` prints the main path only; add a mode that also writes the side branches (tone holes, add-on tubes, valve bypass), with the distance `x` from the start so that the result can be plotted in a spreadsheet.
- [ ] **Use glib2 for file reading and delimiter splitting** (2009): replace the hand-written `get_word`/`strtok` code (also fixes the NULL-token crashes listed above).
- [ ] **`-h` output in the style of `ls --help`** (2009): standard layout for all tools; today the usage texts are free-form Japanese.

## Decisions for the maintainer

- [ ] Decide whether the legacy `calcspd` single-frequency CSV layout (`x,Re p,Im p,dB,comment`; `print_pressure()` is commented out in `calcspd.c`) should come back.
