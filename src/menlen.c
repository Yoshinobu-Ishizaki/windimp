/* 
 * $Id: menlen.c 3 2013-08-03 07:37:16Z yoshinobu $
 */

#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include "kutils.h"
#include "zmensur.h"

extern int optind;
extern char* optarg;
extern char filecomment[];

static char* message[] = {
    "menlen: usage",
    " menlen -[h] <menfile>",
    " ",
    " h: show this message.",
    " メンズールの全長を出力する",
    NULL
};

int main( int argc, char* argv[])
{
    mensur* mensur,*pm;
    char* menpath;
    char c;
    double len = 0.0;

    while( (c=getopt(argc,argv,"hsn")) != EOF ){
	switch(c){
	case '?':
	case 'h':
	    usage(message);
	    break;
	default:
	    break;
	}
    }	
    
    menpath = argv[optind];
    mensur = read_mensur(menpath);

    pm = get_first_men(mensur);
    while( pm->next != NULL ){
	len += pm->r;
	pm = pm->next;
    }
    printf( "%f\n", len*1000.0 );
    
    return 0;
}


