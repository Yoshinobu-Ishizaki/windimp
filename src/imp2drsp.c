/*
 * $Id: imp2drsp.c 3 2013-08-03 07:37:16Z yoshinobu $
 */

#ifndef lint
static char vcid[] = "$Id: imp2drsp.c 3 2013-08-03 07:37:16Z yoshinobu $";
#endif /* lint */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include "kutils.h"

int do_linear = 0;
int do_half = 0;

static char* message[] = {
    "imp2drsp : usage",
    " imp2drsp [options] file.imp",
    " calcimpによって出力されたインピーダンスファイルを読み込み、",
    " ドライバーズレスポンスdrspを計算するプログラム",
    "[options]",
    " -h : このヘルプを表示",
    " -v : バージョンを表示",
    " -L : 上倍音の和を取るときに線形で和を取る",
    "      (ARSIS時代からのdrspはlog値での和を取る)",
    " -H : 上倍音でなく下の倍音のlog値和を取るln(p2) = ln(z1) + ln(z2)",
    "      -L -H 同時指定の場合は-H計算をlinearで敢えて行う",
    NULL
};

void parse_opt(int argc,char* argv[])
{
    int c;

    while( ( c = getopt(argc,argv,"hvHL")) != EOF ){
	switch(c){
	case 'v':
	    printf("%s\n",vcid);
	    exit(0);
	    break;
	case 'h':
	    usage(message);
	    break;
	case 'H':
	    do_half = 1;
	    break;
	case 'L':
	    do_linear = 1;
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
    unsigned long data_count = 1024;
    unsigned long i,count = 0,j,n;
    double *xlist,*ylist,*y2list,*xp,*yp;
    char s[MAX_LINE_BUF],*bf;
    double x,yr,yi,y;

    parse_opt(argc,argv);
    infilename = argv[optind];

    if( infilename == NULL ){
	usage(message);
	exit(255);
    }

    infile = fopen(infilename,"r");
    if( infile == NULL ){
	fprintf(stderr,"cant open %s\n",infilename);
	exit(255);
    }

    xlist = malloc(sizeof(double)*data_count);
    ylist = malloc(sizeof(double)*data_count);
    xp = xlist;
    yp = ylist;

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
	    y = sqrt( yr*yr + yi*yi );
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
    fclose(infile);

    /*最初にコピーしてしまう*/
    y2list = malloc(sizeof(double)* count);
    y2list = memcpy(y2list,ylist,sizeof(double)* count);

    if( !do_half ){
	if( !do_linear ){
	    for( i = 1; i<count; i++)
		y2list[i] = 20*log10(ylist[i]);
	}
	
	for( i = 1; i < count/2; i++ ){
	    if( !do_linear ){
		/* original drsp calc */
		y = 0;
		for( j = i,n = 1; j < count; j+=i,n++ )
		    y += 20*log10(ylist[j]);
	    }else{
		/* linear calc */
		y = 0;
		for( j = i,n = 1; j < count; j+=i,n++ )
		    y += ylist[j];
	    }
	    y2list[i] = y/(n-1);
	}/*for*/
    }else{
	/* do half partial sum */
	if( !do_linear ){
	    /* log calc */
	    for( i = 0; i < count; i++){
		if( i == 0 )
		    y2list[0] = 0.0;
		else if( i == 1 )
		    y2list[1] = 20*log10(ylist[1]);
		else{
		    j = count/2;
			
		    if( count % 2 == 0 ){
			y2list[i] = 20*( log10(ylist[j]) + 
					 log10(ylist[i]) );
		    }else{
			y2list[i] = 20*( 0.5*log10(ylist[j]) + 
					 0.5*log10(ylist[j+1]) +
					 log10(ylist[i]) );
		    }
		}
	    }/*for*/
	}else{
	    /* calc linear */
	    for( i = 0; i < count; i++){
		if( i == 0 )
		    y2list[i] = 0.0;
		else if( i == 1 )
		    y2list[1] = ylist[1];
		else{
		    j = count/2;
		    
		    if( count % 2 == 0 )
			y2list[i] = ylist[j] + ylist[i];
		    else
			y2list[i] = 0.5*(ylist[j]+ylist[j+1]) + ylist[i];
		}
	    }/*for*/
	}
    }


    printf("freq,drsp,dummy\n");
    for( i = 0,xp = xlist,yp = y2list; i < count ; i++,xp++,yp++ ){
	printf("%.10E,%.10E,0\n",*xp,*yp);
    }

    return 0;
}


