AC_INIT([windimp],[1.0.0])

AM_INIT_AUTOMAKE([foreign])

# Check for OS type
AC_CANONICAL_HOST
case $host_os in
  darwin*)
    AC_DEFINE([OS_DARWIN], [1], [Define if on MacOS X])
    os_darwin=yes
    ;;
  *)
    os_darwin=no
    ;;
esac
AM_CONDITIONAL([OS_DARWIN], [test "x$os_darwin" = xyes])

dnl LT_INIT

AC_CONFIG_HEADERS(config.h)

dnl Cannot use libtoolize on MacOS X (2010.12.15)
dnl AC_PROG_LIBTOOL

dnl AC_PROG_MAKE_SET
AC_PROG_CC
dnl CFLAGS from the environment (CFLAGS=... ./configure) is honoured;
dnl the default is chosen by AC_PROG_CC.  -Wall is added in Makefile.am.

dnl set debug option
AC_ARG_ENABLE(debug,debug,
	AC_DEFINE([DEBUG],[],[defines debug symbol]),)

dnl set SJIS runtime charset ( for MinGW )
AC_ARG_ENABLE(sjis,
	[--enable-sjis set SJIS charset on execution ( for MinGW; sources are UTF-8 ).],
	[echo "Enabling SJIS option for $CC"; SJIS_CFLAGS="--input-charset=utf-8 --exec-charset=shift-jis"])
AC_SUBST(SJIS_CFLAGS)
dnl Kanji conversion test -> cannot use on MacOSX
dnl AC_ARG_ENABLE(kanji,
dnl 	[--enable-kanji=sjis set SJIS charset on execution ( for MinGW ).\
dnl 	 --enable-kanji=utf8 set UTF8 charset on execution ( for MacOSX ). ])
dnl AS_IF([test "x$enable_kanji" = "xsjis"],[
dnl     echo "Setting kanji conversion to SJIS"
dnl     SJIS_CFLAGS="--input-charset=utf-8 --exec-charset=shift-jis"
dnl ])
dnl AS_IF([test "x$enable_kanji" = "xutf8"],[
dnl     echo "Setting kanji conversion to UTF8"
dnl     SJIS_CFLAGS="--input-charset=utf-8 --exec-charset=utf-8"
dnl ])
dnl AC_SUBST(SJIS_CFLAGS)

dnl ---- CHECK SOME SPECIAL FUNCTION ----
dnl check for isblank
AC_CHECK_FUNCS(isblank)

AC_CHECK_FUNCS(strsep)

dnl check GLib2
PKG_CHECK_MODULES([GLIB], [glib-2.0 >= 2.12.0], [], [AC_MSG_ERROR([Please install GLib 2 newer than 2.12.0 (libglib2.0-dev)])])

dnl use GSL 
PKG_CHECK_MODULES([GSL], [gsl >= 1.11], [], [AC_MSG_ERROR([Please install GSL newer than 1.11])])
dnl AX_PATH_GSL([1.11],[],[echo "Please install GSL newer than 1.11"]) 

dnl GSL speed up by enabling INLINE 
AC_C_INLINE
if test "$ac_cv_c_inline" != no ; then
   AC_DEFINE(HAVE_INLINE,1,Enable inline code)
   AC_SUBST(HAVE_INLINE)
fi

dnl check for FFTW3 (sfft and formant need it)
PKG_CHECK_MODULES([FFTW], [fftw3 >= 3.0], [], [AC_MSG_ERROR([Please install FFTW3 (libfftw3-dev, http://www.fftw.org/)])])
FFTWLIBS="$FFTW_LIBS"
AC_SUBST(FFTWLIBS)

dnl Checks for cephes math library
if test x$CEPHES_PATH != x"" ; then
   ac_cv_path_cephes=$CEPHES_PATH
   echo "setting path to cephes --- $ac_cv_path_cephes"
else
AC_ARG_WITH([cephes],AS_HELP_STRING([--with-cephes=path],[Set path to cephes library to 'path'. Defining 'CEPHES_PATH' has same functionality.]),[ac_cv_path_cephes=$withval],[echo "please set path to cephes"; ac_cv_path_cephes=''])
fi

CEPHES_LIBS="-L$ac_cv_path_cephes"
CEPHES_CFLAGS="-I$ac_cv_path_cephes"
dnl CEPHES_CFLAGS="-I$ac_cv_path_cephes -I$ac_cv_path_cephes/c9x-complex"
AC_SUBST(CEPHES_LIBS)
AC_SUBST(CEPHES_CFLAGS)

dnl cephes check
LIBS="$LIBS $CEPHES_LIBS"
AC_CHECK_LIB(md,acos)
dnl AC_CHECK_LIB(mc,csin)


dnl make version file
dnl echo $VERSION > VERSION

AC_CONFIG_FILES([Makefile ])
AC_OUTPUT

