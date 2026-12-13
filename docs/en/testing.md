# Testing

[日本語](../ja/testing.md) · [Docs index](../../README.md#documentation)

The regression tests run the installed-style binaries on the data in
[`sample/`](../../sample/) and compare the results with stored golden files.

```sh
cd src
make check                  # build, then run everything below
../tests/run_tests.sh       # only the tests, against ../src
SRC=/path/to/bindir ../tests/run_tests.sh   # test another build
```

`run_tests.sh` needs `python3` (or [`uv`](https://docs.astral.sh/uv/), which is
used when present); no other package is required.

## What a test is

`tests/cases.tsv` has one test per line, tab separated:

```text
name <TAB> command <TAB> files [<TAB> rel_tol <TAB> abs_tol]
calcimp_dansa	calcimp dansa.men	dansa.imp
```

* **command** — the program name followed by its arguments, run inside a fresh
  copy of `sample/` (`$SRC` is the directory of the binaries, so a command may
  also contain `&& "$SRC/other" ...`).
* **files** — files created by the command that are compared in addition to
  standard output and the exit status (`-` for none).  They are deleted
  before the command runs.
* **rel_tol, abs_tol** — optional numeric tolerances (defaults
  $10^{-9}$ relative and $10^{-12}$ absolute).

Expected results are stored in `tests/expected/NAME/` (`stdout`, `rc` and the
listed files).  `tests/compare.py` compares them field by field: numbers must
agree within the tolerance, everything else must be identical.

`tests/check_doc_examples.py` (called by `run_tests.sh`) also verifies that
every `$ command` line inside a ` ```console ` block in the documentation is the
command of one of the tests, so no documented example can go stale.

## Adding or changing a test

1. Append a line to `tests/cases.tsv`.  Put new input files into `sample/`.
2. Generate its golden files: `UPDATE=1 tests/run_tests.sh` (this rewrites
   **all** expected files; check with `git status` that only the files you
   expect changed).
3. Run `tests/run_tests.sh` twice; the result must be the same each time.

Never regenerate goldens to make a failing test pass without understanding
the difference: a changed number is either a bug fix (explain it in the commit
message) or a regression.

## Stronger checks used during development

* **AddressSanitizer / UBSan**

  ```sh
  cp -r src /tmp/asan && make -C /tmp/asan/src clean
  make -C /tmp/asan/src CFLAGS="-O1 -g -fsanitize=address,undefined" \
       LDFLAGS="-fsanitize=address,undefined"
  ASAN_OPTIONS=detect_leaks=0 SRC=/tmp/asan/src tests/run_tests.sh
  ```

* **Uninitialised memory** (ASan cannot see these): build with
  `-ftrivial-auto-var-init=pattern` and run with `MALLOC_PERTURB_=165`
  (also try 90 and 255); any difference from the goldens is a read of
  uninitialised memory.

Several real bugs were found this way; see the [ChangeLog](../../src/ChangeLog).

## Continuous integration

GitHub Actions ([`.github/workflows/ci.yml`](../../.github/workflows/ci.yml)) builds windimp and runs
`make check` on Linux, macOS (Apple Silicon) and Windows (MSYS2 UCRT64) at
every pull request (and on demand).

## What is not tested

* `resppeak` (needs an ARSIS `.resp` file).
* The programs built only for development (see [tools](tools.md)).
* Interactive error paths other than a few (`menlen /dev/null`).
* Numeric results of FFT-based tools (`sfft`, `formant`, `impls2imp`) are
  compared with relaxed tolerances because FFTW may round differently on
  other CPUs.

## Docker

The [`Dockerfile`](../../Dockerfile) builds windimp from the
source tree and runs `make check` while building the image, so a successful
`docker build` also means that all tests passed inside the container.
