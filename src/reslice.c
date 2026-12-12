/*
 * $Id: reslice.c 3 2013-08-03 07:37:16Z yoshinobu $
 */

#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>

#include "kutils.h"
#include "xydata.h"

double pitch = 1.0;
extern char filecomment[];

static char* message[] = {
    "reslice: usage",
    " reslice -h [-p pitch / -x xfile] -n <xyfile>",
    " xyファイルを指定された刻み幅で切り直す",
    " h: show this message.",
    " p: pitch幅を指定",
    " x: pitch指定の代わりに芯線データファイル(xfile)を指定する",
    "    ファイル形式はxyfileと同じ",
    "  pまたはxのオプションは必ずどちらかを指定する必要がある",
    " n: 一行目をコメントでなくデータとして扱う",
    NULL
};

int main( int argc,char* argv[])
{
    char c,*path,xfile[256];
    int i,newcnt,no_comment = 0;
    double x,y,x1,y1,x2,y2,t,xmax,xmin;
    struct xylist *xydata,*newxy;
    struct xy *p,*q;

    strcpy(xfile,"");

    while( (c=getopt(argc,argv,"hnp:x:")) != EOF ){
	switch(c){
	case '?':
	case 'h':
	    usage(message);
	    break;
	case 'n':
	    no_comment = 1;
	    break;
	case 'p':
	    pitch = atof(optarg);
	    break;
	case 'x':
	    strcpy(xfile,optarg);
	    break;
	default:
	    break;
	}
    }	
    
    path = argv[optind];

    xydata = read_xy( path, !no_comment );
    xmin = xydata->data->x;
    xmax = (xydata->data + xydata->count -1)->x;

    if( strlen(xfile) == 0 ){
	newcnt = xmax > xmin ? (xmax-xmin) / pitch + 1 : (xmin-xmax)/pitch + 1;
	
	newxy = malloc(sizeof(struct xylist));
	newxy->data = malloc(sizeof(struct xy) * newcnt);
	newxy->count = newcnt;

	if( xmax < xmin ){
	    pitch *= -1;
	}
	for(i = 0,p = newxy->data; i < newxy->count; i++,p++){
	    p->x = i * pitch + xmin;
	}

    }else{
	newxy = read_xy( xfile, !no_comment);
    }
    /* no error check */
    
    q = xydata->data;
    for( i = 0, p = newxy->data; i < newxy->count; i++,p++){
	x = p->x;
	
	/* エラー回避 */
	if( x == xmax ){
	  p->y = (xydata->data + xydata->count -1)->y;
	  continue;
	}

	if( x == xmin ){
	  p->y = xydata->data->y;
	  continue;
	}

	if( x > xmax || x < xmin ){
	    fprintf(stderr,"x range over! x = %f\n",x);
	    p->y = 0.0;
	    continue;
	}

	/* 先に進めておくのが味噌? */
	if( xmax > xmin ){
	    while( x >= q->x ){
		q++;
	    }
	}else{
	    while( x <= q->x ){
		q++;
	    }
	}
	x2 = q->x; y2 = q->y;

	if( xmax > xmin ){
	    while( x < q->x ){
		q--;
	    }
	}else{
	    while( x > q->x ){
		q--;
	    }
	}
	x1 = q->x; y1 = q->y;

	t = (y2 - y1)/(x2 - x1);
	y = t * (x - x1) + y1;
	p->y = y;
    }
    
    /* output */
    if( !no_comment ){
	printf( "%s\n", xydata->cmtstr );
    }
    for( i = 0,p = newxy->data; i < newxy->count; i++,p++){
	printf("%f,%f,\n",p->x,p->y);
    }

    return 0;
}
