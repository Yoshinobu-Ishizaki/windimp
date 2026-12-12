/* 
 * $Id: righthand.c 3 2013-08-03 07:37:16Z yoshinobu $
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>

#include "kutils.h"
#include "xydata.h"

extern int optind;
extern char* optarg;
int no_comment = 0;
int show_rawdata = 0;
double insert_depth = 220.0;

static char* message[] = {
    "righthand: -[hv] <xyfile>",
    " 太端から細端へ向かう状態のXYデータを読込んで右手補正を掛けて出力する",
    " h: show this message.",
    " n: 一行目をコメントでなくデータとして扱う",
    " r: 右手直径データそのものを出力する。xyfileは指定不要",
    " L: 右手挿入距離を指定する。指定しないとデフォルトの220mmになる。",
    NULL
};

/* migite nemoto */
static double mg1[5] = {
    53850.5913442462,
    -651.892740561032,
    3.0202682136402,
    -0.00622251283612901,
    5.23783146454382E-6
};

/* migite sentan */
static double mg2[5] = {
    3.25485768156112,
    44.978137542976,
    -0.771000030608202,
    0.0097727440203273,
    -0.0000348780907024995
};

int main( int argc, char* argv[])
{
    char* xypath;
    char c;
    struct xylist* xydata;
    unsigned int i;
    double x,y,s,sr,se,x2,y2;


    while( (c=getopt(argc,argv,"hnrL:")) != EOF ){
	switch(c){
	case '?':
	case 'h':
	    usage(message);
	    break;
	case 'n':
	    no_comment = 1;
	    break;
	case 'r':
	    show_rawdata = 1;
	    break;
	case 'L':
	    insert_depth = atof(optarg);
	    break;
	default:
	    break;
	}
    }	
    
    if( !show_rawdata ){
	xypath = argv[optind];
	xydata = read_xy( xypath, !no_comment );

	/* migite hosei */
	printf("%s + migite(L%f)\n", xydata->cmtstr, insert_depth);
	for( i = 0; i < xydata->count; i++ ){
	    x = xydata->data[i].x;
	    y = xydata->data[i].y;
	    x2 = insert_depth - x;
	    if( x2 >= 0 ){
		if( x2 >= 163.888 ){
		    sr = mg1[0] + x2*(mg1[1]+x2*(mg1[2]+x2*(mg1[3]+x2*mg1[4])));
		}else{
		    sr = mg2[0] + x2*(mg2[1]+x2*(mg2[2]+x2*(mg2[3]+x2*mg2[4])));
		}
		s = PI/4*y*y;
		se = s - sr;
		if( se < 0 ){
		    fprintf(stderr,"migite is larger than bell\n");
		    exit(255);
		}
		y2 = sqrt(4/PI*se);
		printf("%f,%f\n",x,y2);
	    }else{
		printf("%f,%f\n",x,y);
	    }
	}
    }else{
	/* show raw righthand data */
	printf("x,section,diameter\n");
	for( x = -130; x <= 220; x+=2.0 ){
	    x2 = 220 - x;
	    if( x2 >= 163.888 )
		sr = mg1[0] + x2*(mg1[1]+x2*(mg1[2]+x2*(mg1[3]+x2*mg1[4])));
	    else
		sr = mg2[0] + x2*(mg2[1]+x2*(mg2[2]+x2*(mg2[3]+x2*mg2[4])));
	    
	    y = sqrt(4/PI*sr);
	    printf("%f,%f,%f\n",x2,sr,y);
	}
    }
    return 0;
}


