# Third-party notices

The windimp source code is released under the [MIT License](LICENSE), with the
exceptions below, which keep their own terms.

## Files that are not under the MIT License

| file | origin | terms |
|------|--------|-------|
| `src/aiff.c` | Contains the IEEE 80-bit extended-float conversion routines "Copyright (C) 1988-1991 Apple Computer, Inc. All rights reserved" (the file header also says it was written with reference to the `aiff.c` of SoX and Apple's AIFF reference). | The terms of the original sources apply to this file (no license text is included in it). It was deliberately left out of the MIT relicensing. |
| `cephes-lib.zip` | The Cephes Math Library 2.8 by Stephen L. Moshier, arranged for autotools by Y. Ishizaki. | The terms of the Cephes library apply. The archive also contains a `COPYING` file with the GPL version 2 text that was added for the packaging. |

The programs that use these files (all tools that read or write AIFF files,
and everything that links Cephes) are built from them, so check these terms
before redistributing binaries.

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
