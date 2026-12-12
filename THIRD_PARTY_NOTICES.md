# Third-party notices

The windimp source code is released under the [MIT License](LICENSE).

## Libraries linked by the programs

These are not part of this repository, but a binary that links them (the
Docker image, the Windows package from `make bin`) is subject to their
licenses.

| library | license |
|---------|---------|
| [GSL](https://www.gnu.org/software/gsl/) | GNU GPL (version 3) |
| [FFTW3](http://www.fftw.org/) | GNU GPL (version 2 or later) |
| [GLib 2](https://www.gtk.org/) | GNU LGPL (version 2.1 or later) |

Because GSL and FFTW3 are GPL libraries, **binaries** of windimp that link
them must be distributed under the GPL even though the windimp source files
are MIT licensed.
