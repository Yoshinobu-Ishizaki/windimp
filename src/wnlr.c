/*
  $Id: wnlr.c 3 2013-08-03 07:37:16Z yoshinobu $
  Weak NonLinear Response 計算プログラム

  計算内容
  入力部でのベルヌーイ流を仮定して、アパチュア振動は無いものとした場合に、
  基本線形波がサイン波によって励起される非線型部分の一周期実効値は
  E = 2/rho int( dv |Zv/(v-w)|^2 ( 1 - w/(2pi) sin(2piv/(v-w))))
  と計算される。(石崎手書きノート)
  -> /(v-w)^2があるとダンピングが強すぎる?
  これをw全周波数について計算するプログラムである。
  Zvは入力インピーダンス特性。rhoは空気密度で、このプログラムでは2/rhoは省いた。

*/

/* 2003.10.08 うまく行かない */

#include "kutils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <math.h>

#ifndef lint
static char vcid[] = "$Id: wnlr.c 3 2013-08-03 07:37:16Z yoshinobu $";
#endif /* lint */

extern int optind;
extern char* optarg;

/*  char header[MAX_LINE_BUF]; */

static char* message[] = {
    "wnlr : usage",
    " wnlr [options] \"file.imp\" ",
    " [options]",
    " -h : show this message",
    " -v : show version"
    "",
    " このプログラムは入力インピーダンス特性から弱非線型発振特性を計算します",
    " 計算結果は標準出力に出力されます。",
    NULL,
};

void parse_opt(int argc,char* argv[])
{
    int c;

    while( (c = getopt(argc,argv,"hv")) != EOF ){
	switch( c ){
	case 'h':
	    usage(message);
	    exit(0);
	    break;
	case 'v':
	    fprintf(stderr,"wnlr %s\n",vcid);
	    exit(0);
	    break;
	default:
	    break;
	}
    }
}

int main( int argc, char *argv[])
{
    char s[MAX_LINE_BUF];
    char* fname;
    FILE* fd;
    double *xlist,*ylist,*zlist;
    double *xp,*yp,*zp;
    double x,yr,yi,y,z,w,v,tau;
    unsigned int i,j,count,data_count = 801;
    char* bf;

    parse_opt(argc,argv);
    fname = argv[optind];
    
    
    /* ---------- reading impedance data ---------- */
    fd = fopen(fname,"r");
    if( fd == NULL ){
	fprintf(stderr,"cant open file %s\n",fname);
	exit(255);
    }

    xlist = malloc(sizeof(double)*data_count);
    ylist = malloc(sizeof(double)*data_count);
    xp = xlist;
    yp = ylist;

    count = 0;
    fgetstr(s,MAX_LINE_BUF,fd); /* 1st line is header */
    while( fgetstr(s,MAX_LINE_BUF,fd) != NULL ){
	count++;
	bf = strtok(s,",");
	if( bf != NULL ){
	    x = atof(bf);
	    bf = strtok(NULL,",");
	    yr = atof(bf);
	    bf = strtok(NULL,",");
	    yi = atof(bf);
	    y =  yr*yr + yi*yi ; /* 絶対値の二乗 */
	    if( xp == xlist + data_count ){
		data_count += 1024;
		xlist = realloc( xlist,sizeof(double)*data_count);
		ylist = realloc( ylist,sizeof(double)*data_count);
		xp = xlist + data_count -1024;
		yp = ylist + data_count -1024;
	    }
	    *xp = x;
	    *yp = y;
	}
	xp++;
	yp++;
    }

    fclose(fd);
    
    /* ---------- calculating WNLR ---------- */
    zlist = m_malloc( sizeof(double) * count );
    zp = zlist;
    for( i = 0; i < count; i++,zp++){
	w = PI2 * xlist[i];

	if( w == 0 ){
	    *zp = 0;
	}else{
	    tau = PI2/w;
	    z = 0;
	    for( j = 0; j < count ; j++){
		v = PI2 * xlist[j];
		y = ylist[j];
		if( y != 0 ){
		    /* /(v-w)^2 をわざと落とす */
		    if( fabs(v - w) > 1.0E-6 ){
			/*  z += ( 1 - sin(tau*(v-w))/(v-w)/tau )/(v-w)/(v-w) * y; */
			z += ( sin(tau*(v-w))/(v-w)/tau ) * y;
		    }else{
			/*  z += tau*tau/6*y; */
			z += y;
		    }
		}
	    }
	    /* 最後に平方根にする */
	    *zp = sqrt(z);
	}
    }

    /* ---------- output ---------- */
    printf("frq,wlnr,dummy,log\n"); /* logも出力 */

    zp = zlist;
    xp = xlist;
    for( i = 0; i < count ; i++,xp++,zp++){
	z = *zp;
	if( z == 0 )
	    printf("%f,%f,0,0\n",*xp,z);
	else
	    printf("%f,%f,0,%f\n",*xp,z,20*log10(z) );
    }

    return 0;
}
