/* 
 * $Id: menvol.c 3 2013-08-03 07:37:16Z yoshinobu $
 */

#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>

#include "kutils.h"
#include "zmensur.h"

extern int optind;
extern char* optarg;
extern char filecomment[];

double thickness = 0.5;

static char* message[] = {
    "menlen: usage",
    " menvol -[ht:] <menfile>",
    " ",
    " h: show this message.",
    " t: 板厚を指定(default 0.5mm)",
    " メンズールの殻の体積を出力する(単位はmm^3)。",
    " 板厚は形状に垂直方向オフセットとして計算される",
    NULL
};

int main( int argc, char* argv[])
{
    mensur* mensur,*pm;
    char* menpath;
    char c;
    double vol = 0.0;
    double l,v,d1,d2,tt;

    while( (c=getopt(argc,argv,"ht:")) != EOF ){
	switch(c){
	case '?':
	case 'h':
	    usage(message);
	    break;
	case 't':
	    thickness = atof(optarg);
	    break;
	default:
	    break;
	}
    }	
    
    menpath = argv[optind];
    mensur = read_mensur(menpath);

    /* unit is mks, so thickness should be conv to meter */
    pm = get_first_men(mensur);
    while( pm != NULL ){
	l = pm->r;
	if( l > 0 ){
	    d1 = pm->df;
	    d2 = pm->db;
	    if( d1 != d2 ){
		tt = thickness*0.001 * sqrt( pow(l,2) + pow( d2 - d1,2)*0.25 ) / l;
	    }else{
		tt = thickness*0.001;
	    }

	    v = PI*l*tt*0.5*(d1+d2+2*tt);
	    vol += v;
	}else
	    break;
	pm = pm->next;
    }
    /* unit conv to mm */
    printf( "%f\n", vol*1000000000.0 );
    
    return 0;
}


