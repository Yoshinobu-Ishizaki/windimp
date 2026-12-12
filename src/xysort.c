/* $Id: xysort.c 3 2013-08-03 07:37:16Z yoshinobu $ */

/* 
 * xyデータを各点がもっとも近接するようにソートしなおす。
 * stdinを読み込み、stdoutに吐き出すだけ。
 */

#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include "kutils.h"
#include "xydata.h"

#ifndef lint
static char vcid[] = "$Id: xysort.c 3 2013-08-03 07:37:16Z yoshinobu $";
#endif /* lint */

extern int optind;
extern char* optarg;

static char* message[] = {
    "xysort",
    "このプログラムはカンマ区切りのxyデータを読み込み,",
    "最初の点から順に距離のもっとも近い順に並び替えるものです。",
    "dxf2xyなどによるデータは端点位置が先頭に無いことがあるので,",
    "あらかじめ端点位置だけ先頭に持ってきておく必要があるかもしれない。",
    "usage:",
    "xysort [options] <filename>",
    "filenameを指定しなければ標準入力化からデータを読み込みます。",
    "options:",
    " -h : このヘルプメッセージを表示する。",
    " -v : バージョンを表示する。",
    NULL
};

void parse_opt(int argc,char* argv[])
{
    int c;

    while( (c=getopt(argc,argv,"hv")) != EOF ){
	switch(c){
	case 'h':
	    usage(message);
	    break;
	case 'v':
	    printf("%s\n",vcid);
	    exit(0);
	    break;
	case '?':
	    fprintf(stderr,"unrecognizable option %c\n",optopt);
	    exit(255);
	    break;
	}
    }
}

/* comparison function */
int distance( struct xy* pt1, struct xy* pt2 )
{
    long c;
    double d;
    
    d = sqrt( (pt1->x - pt2->x)*(pt1->x - pt2->x) + 
	(pt1->y - pt2->y)*(pt1->y - pt2->y) );
    c = d * 1000; /* ugh, hard coding... */

    return c;
}

int main ( int argc, char* argv[] )
{
    char* infilename = NULL;
    struct xylist* lst;
 /* for sorting */

    /* option handling */
    parse_opt(argc,argv);
    infilename = argv[optind];

    /* reading input */
    lst = read_xy( infilename,1 ); /* ugh, file comment */

    /* sorting */
    sort_xy(lst);
    
    /* output */
    print_xy(lst);

    return 0;
}
