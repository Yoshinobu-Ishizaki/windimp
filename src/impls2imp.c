/*
 * $Id: impls2imp.c 3 2013-08-03 07:37:16Z yoshinobu $
 * impls2impの逆を行う
 */

#ifndef lint
static char vcid[] = "$Id: impls2imp.c 3 2013-08-03 07:37:16Z yoshinobu $";
#endif /* lint */

#include "kutils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>

#include <fftw3.h>

#define DSIZE 2048

static char* message[] = {
    "impls2imp : usage",
    " impls2imp -h -v file.imp",
    " インパルスレスポンスを読込みフーリエ変換を行い、インピーダンスを出力する",
    "",
    " -h : このヘルプを表示",
    " -v : バージョンを表示",
    NULL
};

void parse_opt(int argc,char* argv[])
{
    int c;

    while( ( c = getopt(argc,argv,"hv")) != EOF ){
	switch(c){
	case 'v':
	    printf("%s\n",vcid);
	    exit(0);
	    break;
	case 'h':
	    usage(message);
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
    unsigned long i,count = 0,count2;
    double *xl,*yl,*re,*im,*xp,*yp,*rp,*ip,g,sf;
	fftw_complex *imp;
	fftw_plan plan;
    char s[MAX_LINE_BUF],*bf;
    double x,y,df,did,mag;

    parse_opt(argc,argv);
    infilename = argv[optind];

    if( infilename == NULL ){ /* xl, yl would be used uninitialised below */
	usage(message);
    }

    /* read data */
    if( infilename != NULL ){
	infile = fopen(infilename,"r");
	if( infile == NULL ){
	    fprintf(stderr,"cant open %s\n",infilename);
	    exit(255);
	}
	
	xl = m_malloc(sizeof(double)*data_count);
	yl = m_malloc(sizeof(double)*data_count);

	xp = xl;
	yp = yl;

	fgetstr(s,MAX_LINE_BUF,infile); /* 1st line is header */
	while( fgetstr(s,MAX_LINE_BUF,infile) != NULL ){
	    count++;
	    bf = strtok(s,",");
	    if( bf != NULL ){
		x = atof(bf);
		bf = strtok(NULL,",");
		y = ( bf != NULL ) ? atof(bf) : 0.0; /* line without a comma */

		if( xp == xl + data_count ){
		    data_count += DSIZE;
		    xl = m_realloc( xl,sizeof(double)*data_count);
		    yl = m_realloc( yl,sizeof(double)*data_count);
		    xp = xl + data_count -DSIZE;
		    yp = yl + data_count -DSIZE;
		}
		*xp = x;
		*yp = y;
	    }
	    xp++;
	    yp++;
	}
	fclose(infile);
	/* count--; iranai hazu */

	df = 1/(xl[1]*count);
#if 0
	printf("data num = %ld\n",count);
	printf("delta t = %.8e\n",dt);
#endif
	}
	
	/* imp will hold complex output (count/2+1 complex values). Use fftw_malloc */
	imp = fftw_malloc( sizeof(fftw_complex) * (count/2 + 1) );

	/* FFT: real to complex */
	plan = fftw_plan_dft_r2c_1d((int)count, yl, imp, FFTW_ESTIMATE);
	fftw_execute(plan);

	count2 = count/2 + 1; /* 1ko ooi */
	re = m_malloc(sizeof(double) * count2 );
	im = m_malloc(sizeof(double) * count2 );

	rp = re;
	ip = im;
	for( i = 0; i < count2 ; i++ ){
		*rp = imp[i][0];
		/* FFTW3 r2c output: bin i is imp[i] (imp[count-i] was the FFTW2
		   halfcomplex layout and read past the array for small i) */
		if( i != 0 && i != count2-1)
			*ip = imp[i][1];
		else
			*ip = 0.0;
		rp++;
		ip++;
	}
       
	/* reverse filtering */
	for( i = 0; i < count2 ; i++ ){
	    did = ((double)i-(double)count2)/((double)count2);
	    g = 1.0 - exp(-pow(5.12*did,2));
	    if( g != 0 ){
		re[i] /= g;
		im[i] /= g;
	    }
#if 0
	    printf("%f\n",g);
#endif 
	}
	
	/* Z(f) = integral of h(t) exp(-i 2 pi f t) dt: multiply the sum by the
	   time step (up to 1.3.1 it was divided by count/2+1, which gave twice
	   the impedance after imp2impls) */
	sf = xl[1];
	printf("freq,real,imag,mag\n");
	for( i = 0; i < count2 ; i++ ){
	    /* scaling is done by here ? -> YES! */
	    /* 簡単なcosのインピーダンスを計算してみれば確認できるが、
	       こちらがスケーリング側(Nで割る)になる(2002.12.12) */
	    x = re[i]*sf;
	    y = im[i]*sf;
	    
	    if( x != 0 || y != 0 )
		mag = 10*log10(x*x+y*y);
	    else 
		mag = 0.0;
	    
	    printf("%.10E,%.10E,%.10E,%.10E\n",i*df,x,y,mag); 
	}

    return 0;
}


