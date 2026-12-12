/*
 * $Id: reversemen.c 3 2013-08-03 07:37:16Z yoshinobu $
 */

#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>

#include "kutils.h"
#include "zmensur.h"

extern int optind;
extern char* optarg;

#ifndef lint
static char vcid[] = "$Id: reversemen.c 3 2013-08-03 07:37:16Z yoshinobu $";
#endif /* lint */

extern char filecomment[];
int no_comment = 0;

static char* message[] = {
    "reversemen: usage",
    " reversemen -[nhv] <menfile>",
    "",
    "reverse mensur file",
    " -h : show this help",
    " -v : show version",
    " -n : assume 1st line is data not comment",
    NULL
};

void parse_opt( int argc, char* argv[] )
{
    int c;

    while( (c=getopt(argc,argv,"hnv")) != EOF ){
	switch(c){
	case 'h':
	    usage(message);
	    exit(0);
	    break;
	case 'v':
	    printf("%s\n",vcid);
	    exit(0);
	case 'n':
	    no_comment = 1;
	    break;
	}
    }
}

int main( int argc, char* argv[])
{
    mensur* mensur;
    char* menpath;

    parse_opt(argc,argv);

    menpath = argv[optind];

    mensur = read_mensur(menpath);
    if( !no_comment )
	print_men_reverse( mensur,filecomment );
    else 
	print_men_reverse( mensur,"");

    exit(0);
}
