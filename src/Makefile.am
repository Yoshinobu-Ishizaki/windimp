#$Id: Makefile.am 3 2013-08-03 07:37:16Z yoshinobu $

AM_CFLAGS = -Wall @SJIS_CFLAGS@ @GLIB_CFLAGS@ @GSL_CFLAGS@ @FFTW_CFLAGS@
LDADD = @GLIB_LIBS@ @GSL_LIBS@

bin_PROGRAMS = calcimp xy2men men2xy reversemen \
	reslice smoothing menlen righthand menvol \
	imp2drsp imppeak calcspd imp2impls blow imp2corr \
	impls2imp zmen2men imp2adm sblow \
	resppeak sfft formant xysort intrplte

noinst_PROGRAMS = testcdiv specfun_test snps \
	funcptr tblow  bernoulli vergezrodet wnlr \
	radimp test_imp aiffread notetest polyfittest

calcimp_SOURCES = calcimp.c calcimp.h zmensur.c zmensur.h kutils.c kutils.h xydata.c xydata.h specfun.c specfun.h

xy2men_SOURCES = xy2men.c xydata.c xydata.h kutils.c kutils.h  \
	zmensur.h zmensur.c specfun.c specfun.h
men2xy_SOURCES = men2xy.c kutils.c kutils.h  zmensur.c zmensur.h xydata.c xydata.h specfun.c specfun.h
reversemen_SOURCES = reversemen.c zmensur.c zmensur.h kutils.c kutils.h xydata.c xydata.h specfun.c specfun.h
reslice_SOURCES = reslice.c xydata.c xydata.h kutils.c kutils.h 

smoothing_SOURCES = smoothing.c smooth_core.c smooth_core.h fft.c \
	 xydata.c xydata.h kutils.c kutils.h 
menlen_SOURCES = menlen.c zmensur.c zmensur.h kutils.c kutils.h xydata.c xydata.h specfun.c specfun.h
righthand_SOURCES = righthand.c xydata.c xydata.h zmensur.c zmensur.h \
	kutils.c kutils.h specfun.c specfun.h
menvol_SOURCES = menvol.c zmensur.c zmensur.h kutils.c kutils.h kutils.h xydata.c specfun.c specfun.h

calcspd_SOURCES = calcspd.c calcimp.h kutils.c kutils.h  \
	          zmensur.c zmensur.h xydata.c xydata.h specfun.c specfun.h
# zmensur_test_SOURCES = zmensur_test.c zmensur.c zmensur.h
zmen2men_SOURCES = zmen2men.c zmensur.c zmensur.h kutils.c kutils.h xydata.c specfun.c specfun.h
imppeak_SOURCES = imppeak.c kutils.c kutils.h xydata.c xydata.h polyfit.c \
	polyfit.h note.c note.h  # calc_peak.c matutil.c matutil.h matinv.c  OLD ( 2010.01.08 )
#imppeak_CFLAGS = $(AM_CFLAGS) @GSL_CFLAGS@
#imppeak_LDADD = @GSL_LIBS@

imp2drsp_SOURCES = imp2drsp.c kutils.c kutils.h  
imp2corr_SOURCES = imp2corr.c kutils.c kutils.h  
imp2adm_SOURCES = imp2adm.c kutils.c kutils.h 

imp2impls_SOURCES = imp2impls.c kutils.c kutils.h 
#imp2impls_LDFLAGS = -lrfftw -lfftw # -lm 
imp2impls_LDADD = @FFTWLIBS@

impls2imp_SOURCES = impls2imp.c kutils.c kutils.h 
#impls2imp_LDFLAGS = -lrfftw -lfftw # -lm 
impls2imp_LDADD = @FFTWLIBS@

blow_SOURCES = blow.c kutils.c kutils.h  aiff.c aiff.h \
	read_aiff.c write_aiff.c
sblow_SOURCES = sblow.c kutils.c kutils.h aiff.c aiff.h \
	read_aiff.c write_aiff.c
tblow_SOURCES = tblow.c kutils.c kutils.h  aiff.c aiff.h read_aiff.c \
	write_aiff.c
bernoulli_SOURCES = bernoulli.c kutils.c kutils.h  aiff.c aiff.h \
	read_aiff.c write_aiff.c
vergezrodet_SOURCES = vergezrodet.c kutils.c kutils.h  aiff.c aiff.h \
	read_aiff.c write_aiff.c
snps_SOURCES = snps.c kutils.c kutils.h  aiff.c aiff.h read_aiff.c write_aiff.c
wnlr_SOURCES = wnlr.c kutils.c kutils.h  aiff.c aiff.h read_aiff.c write_aiff.c

radimp_SOURCES = radimp.c kutils.c kutils.h zmensur.c zmensur.h xydata.c xydata.h specfun.c specfun.h

testcdiv_SOURCES = testcdiv.c
specfun_test_SOURCES = specfun_test.c specfun.c specfun.h
funcptr_SOURCES = funcptr.c
test_imp_SOURCES = test_imp.c

xysort_SOURCES = xysort.c xydata.c kutils.c xydata.h kutils.h

resppeak_SOURCES = resppeak.c kutils.c kutils.h xydata.c xydata.h \
	calc_peak.c matutil.c matutil.h matinv.c specfun.c specfun.h

sfft_SOURCES = sfft.c window.c kutils.c kutils.h  aiff.c aiff.h \
	read_aiff.c write_aiff.c 
#sfft_LDFLAGS = -lrfftw -lfftw
sfft_LDADD = @FFTWLIBS@

formant_SOURCES = formant.c window.c kutils.c kutils.h  aiff.c aiff.h \
	read_aiff.c write_aiff.c
#formant_LDFLAGS = -lrfftw -lfftw
formant_LDADD = @FFTWLIBS@

aiffread_SOURCES = aiffread.c kutils.c kutils.h  aiff.c aiff.h \
	read_aiff.c write_aiff.c 

intrplte_SOURCES = intrplte.c xydata.c kutils.c
#intrplte_CFLAGS = $(AM_CFLAGS) @GSL_CFLAGS@
#intrplte_LDADD = @GSL_LIBS@

notetest_SOURCES = notetest.c note.c note.h

polyfittest_SOURCES = polyfit.c polyfit.h polyfittest.c xydata.c xydata.h kutils.c kutils.h
#polyfittest_CFLAGS = $(AM_CFLAGS) @GSL_CFLAGS@
#polyfittest_LDADD = @GSL_LIBS@

##
EXTRA_DIST = sample tosjis.sh

# "make check" runs the golden-output tests in ../tests against the binaries
# built here.
check-local: all
	SRC="$(abs_builddir)" "$(abs_srcdir)/../tests/run_tests.sh"

snapshot:
	$(MAKE) dist distdir=windimp-`date +%Y%m%d`

#tag:
#	etags *.[ch]

# copy exe files to windimp_bin ( for Win )
bin:
	rm -rf windimp_bin
	mkdir windimp_bin
#	echo $(VERSION) > windimp_bin/VERSION
	cp -f $(bin_PROGRAMS) windimp_bin/
	-cp -f ../README.md windimp_bin/ 2>/dev/null || true
	-cp -f ChangeLog windimp_bin/ 2>/dev/null || true
	-cp -f ../README.ja.md windimp_bin/ 2>/dev/null || true
	-cp -rf ../docs windimp_bin/ 2>/dev/null || true

