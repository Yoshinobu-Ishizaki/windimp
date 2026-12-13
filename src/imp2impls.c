/*
 * $Id: imp2impls.c 3 2013-08-03 07:37:16Z yoshinobu $
 */

#ifndef lint
static char vcid[] = "$Id: imp2impls.c 3 2013-08-03 07:37:16Z yoshinobu $";
#endif /* lint */

#include "kutils.h"

#define CAUSAL_TAIL 8 /* samples at the end that belong to t < 0 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>

#include <fftw3.h>

int frsp_mode = 0;
int diff_mode = 0;

#define DSIZE 2048

static char* message[] = {
    "imp2impls : usage",
    " imp2impls -h -v file.imp",
    " calcimpによって出力されたインピーダンスファイルを読み込み、",
    " 逆フーリエ変換を行いインパルスレスポンスを出力するプログラム",
    "",
    " -h : このヘルプを表示",
    " -v : バージョンを表示",
    " -f : FRARSISによる.frspファイルを仮定する(33行スキップ)",
    " -d : インパルスの微分を求める。(iw)をインピーダンスに掛けて逆フーリエ変換",
    NULL
};

void parse_opt(int argc,char* argv[])
{
    int c;

    while( ( c = getopt(argc,argv,"hvfd")) != EOF ){
	switch(c){
	case 'v':
	    printf("%s\n",vcid);
	    exit(0);
	    break;
	case 'h':
	    usage(message);
	    break;
	case 'f':
	    frsp_mode = 1;
	    break;
	case 'd':
	    diff_mode = 1;
	    break;
	default:
	    break;
	}
    }
}

int main( int argc,char* argv[])
{
    char* infilename;
    FILE* infile;
    unsigned long data_count = DSIZE;
    unsigned long i,count = 0;
    double *xl,*re,*im,*xp,*rp,*ip,g;
	double *fft,*tm;
	fftw_complex *cbuf;
	fftw_plan plan;
    char s[MAX_LINE_BUF],*bf;
    double x,yr,yi,dt,did;

    parse_opt(argc,argv);
    infilename = argv[optind];

    /* read data */
    if( infilename != NULL ){
	infile = fopen(infilename,"r");
	if( infile == NULL ){
	    fprintf(stderr,"cant open %s\n",infilename);
	    exit(255);
	}
	
	xl = malloc(sizeof(double)*data_count);
	re = malloc(sizeof(double)*data_count);
	im = malloc(sizeof(double)*data_count);
	xp = xl;
	rp = re;
	ip = im;

	fgetstr(s,MAX_LINE_BUF,infile); /* 1st line is header */
	if( frsp_mode ){/* FRARSIS DATA */
	    for( i = 0; i < 33; i++)
		fgetstr(s,MAX_LINE_BUF,infile);
	}
	
	while( fgetstr(s,MAX_LINE_BUF,infile) != NULL ){
	    count++;
	    bf = strtok(s,",");
	    if( bf != NULL ){
		x = atof(bf);
		bf = strtok(NULL,",");
		yr = atof(bf);
		bf = strtok(NULL,",");
		yi = atof(bf);
		/* mag ha yoma nai */

		if( xp == xl + data_count ){
		    data_count += DSIZE;
		    xl = realloc( xl,sizeof(double)*data_count);
		    re = realloc( re,sizeof(double)*data_count);
		    im = realloc(im,sizeof(double)*data_count);
		    xp = xl + data_count -DSIZE;
		    rp = re + data_count -DSIZE;
		    ip = im + data_count - DSIZE;
		}
		*xp = x;
		*rp = yr;
		*ip = yi;
	    }
	    xp++;
	    rp++;
	    ip++;
	}
	fclose(infile);
	count--; /* imp ha 1 ooi node */

	dt = 1/(xl[1]*count*2);
#if 0
	printf("data num = %ld\n",count);
	printf("delta t = %.8e\n",dt);
#endif
	/* differential */
	if( diff_mode ){
	    for( i = 0; i < count ; i++ ){
		yr = - im[i] * xl[i] * PI2;
		im[i] = re[i] * xl[i] * PI2;
		re[i] = yr;
	    }
	}

	/* filtering */
	for( i = 0; i < count ; i++ ){
	    did = ((double)i-(double)count)/((double)count);
	    g = 1.0 - exp(-pow(5.12*did,2));
	    re[i] *= g;
	    im[i] *= g;
#if 0
	    printf("%f\n",g);
#endif 
	}
	
	/* allocate real buffers for complex interleaved data and output */
	fft = malloc( sizeof(double) * count * 2);
	tm = malloc( sizeof(double) * count * 2 );
	/* FFTW3: create complex buffer length count (N complex samples) */
	/* c2r of length 2*count needs count+1 complex bins (DC .. Nyquist) */
	cbuf = fftw_malloc(sizeof(fftw_complex) * (count + 1));
	if( fft == NULL || tm == NULL || cbuf == NULL ){
	    fprintf(stderr,"cant allocate memory\n");
	    exit(255);
	}

	/* store data to complex buffer (frequency domain) */
	for( i = 0; i < count; i++){
		cbuf[i][0] = re[i];
		cbuf[i][1] = im[i];
	}
	/* Nyquist bin: it used to be read past the end of cbuf.  The low-pass
	   filter above is 0 there (g -> 0 at the band edge), so use 0. */
	cbuf[count][0] = 0.0;
	cbuf[count][1] = 0.0;

	/* inverse FFT: complex-to-real of length 2*count (count+1 input bins) */
	plan = fftw_plan_dft_c2r_1d((int)(count*2), cbuf, tm, FFTW_ESTIMATE);
	fftw_execute(plan);

	/* h(t) = integral of Z(f) exp(i 2 pi f t) df: the unnormalised
	   inverse FFT is a sum over the bins, so multiply by the frequency
	   step df = xl[1].  Up to 1.3.1 this factor was missing, so the
	   response (and the coupling of the bore in blow etc.) was too small
	   by df and depended on the step of calcimp -s. */

	/* The low-pass filter smears the spike at t = 0 over a few samples
	   to both sides; the inverse FFT is periodic, so the part before
	   t = 0 lands at the end of the response.  A response is causal:
	   that part is moved to t = 0 (its sum is added to h(0)), which keeps
	   its area and so the impedance at low frequencies, and the end is
	   set to 0.  Up to 1.7.1 it stayed and echoed a sharp transient once per
	   response length in blow. */
	if( count*2 > 4*CAUSAL_TAIL ){
	    unsigned long n2 = count*2, k;
	    for( k = 1; k <= CAUSAL_TAIL; k++ ){
		tm[0] += tm[n2 - k];
		tm[n2 - k] = 0.0;
	    }
	}

	printf("time,response\n");
	for( i = 0; i < count * 2 ; i++ ){
	    printf("%.10E,%.10E\n",i*dt,tm[i]*xl[1]);
	}
    }

    return 0;
}


