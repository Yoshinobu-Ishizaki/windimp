/*
 * $Id: smoothing.c 3 2013-08-03 07:37:16Z yoshinobu $
 * XYデータをスムージングするプログラム
 * MacのFILTWとほぼ同じ動作をするがスムージングの核函数は
 * ガウス分布を使っている
 */

#include <unistd.h>
#include <getopt.h>
#include "kutils.h"
#include "xydata.h"
#include "smooth_core.h"

extern int optind;
extern char *optarg;

char *infilename;
int smth_width = 10;

static char *message[] = {
    "usage : smoothing -n pts <file.xy>",
    " n: set (2*pts+1) as band width for smoothing (default: pts = 10)",
    "",
    " this program smoothes xydata file",
    NULL
};

void parse_opt(int ac,char *av[])
{
    int c;

    while( (c = getopt(ac,av,"hn:")) != EOF ){
	switch(c){
	case 'h':
	    usage(message);
	    break;
	case 'n':
	    smth_width = atoi(optarg);
	    break;
	default:
	    break;
	}
    }

    infilename = av[optind];
}

int main( int argc,char* argv[])
{
    struct xylist *inxy,*outxy;

    parse_opt(argc,argv);

    inxy = read_xy( infilename, 1 ); /* ugh, comment string */

    outxy = smooth_xy( inxy,smth_width );

    print_xy( outxy );

    return 0;
}
