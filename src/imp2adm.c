/*
 * $Id: imp2adm.c 3 2013-08-03 07:37:16Z yoshinobu $
 * 入力インピーダンスのをアドミッタンスに変換する
 * 単に逆数を取っているだけではある。
 */

#ifndef lint
static char vcid[] = "$Id: imp2adm.c 3 2013-08-03 07:37:16Z yoshinobu $";
#endif /* lint */

#include "kutils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>

#include <complex.h> /* cephes math library */

#define DSIZE 2048
int calc_admittance = 0;

static char* message[] = {
    "imp2adm : usage",
    " imp2adm -[hva] file.imp",
    " calcimpによって出力されたインピーダンスファイルを読み込み、",
    " 逆数を取ってアドミッタンスを出力する。",
    "<options>",
    " h : このヘルプを表示",
    " v : バージョンを表示",
    NULL
};

void parse_opt(int argc,char* argv[])
{
    int c;

    while( ( c = getopt(argc,argv,"hva")) != EOF ){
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
    long data_count = DSIZE;
    long count = 0;
    long i; /* signed for negative id */
    double *xl,*xp,mag;
    char s[MAX_LINE_BUF],*bf;
    double x,yr,yi;
    double complex z,*zl,*zp;


    parse_opt(argc,argv);
    infilename = argv[optind];

    /* read data */
    if( infilename != NULL ){
	infile = fopen(infilename,"r");
	if( infile == NULL ){
	    fprintf(stderr,"cant open %s\n",infilename);
	    exit(-1);
	}
	
	xl = m_malloc(sizeof(double)*data_count);
	zl = m_malloc(sizeof(double complex)*data_count);
	
	xp = xl;
	zp = zl;

	fgetstr(s,MAX_LINE_BUF,infile); /* 1st line is header */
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
		z = yr + yi * I;

		if( xp == xl + data_count ){
		    data_count += DSIZE;
		    xl = m_realloc( xl,sizeof(double)*data_count);
		    zl = m_realloc( zl,sizeof(double complex)*data_count);
		    xp = xl + data_count -DSIZE;
		    zp = zl + data_count -DSIZE;
		}
		*xp = x;
		if( yr == 0 && yi == 0 )
		    *zp = 0.0;
		else
		    *zp = 1/z;
	    }
	    xp++;
	    zp++;
	}
	fclose(infile);
	/* read end. 'count' is number of data. */
#if 0
	printf("data num = %ld\n",count);
	printf("delta t = %.8e\n",dt);
#endif
	/* print admittance */
	printf("freq,real,imag,mag\n");
	for( i = 0; i < count; i++){
	    if( i != 0 )
		mag = 20 * log10( cabs(zl[i]) );
	    else 
		mag = 0.0;

	    printf("%.10E,%.10E,%.10E,%.10E\n",
		   xl[i],creal(zl[i]),cimag(zl[i]),mag);
	}
    }/* file */
    return 0;
}


