/* 
 * xy2men
 * $Id: xy2men.c 3 2013-08-03 07:37:16Z yoshinobu $
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>

#include "zmensur.h"
#include "kutils.h"
#include "xydata.h"

extern int optind;
extern char* optarg;
int no_comment = 0;

static char prgname[] = "xy2men";
static char* message[] = {
  "Usage: xy2men [OPTION]... \"xyfile\"",
  " XYファイルを読み込みMEN形式にし、標準出力に出力する。",
  " ファイルを指定しなければ標準入力から読み込む。",
  "",
  " -h : このヘルプを表示。",
  " -v : バージョンを表示。",
  " -n : 一行目をコメントでなくデータとして扱う。",
  NULL
};

mensur* xy2men(struct xylist* inxy)
{
  mensur* buf = NULL;
  unsigned int i;
  struct xy* p;
  double r1,r2;

  if( inxy != NULL ){
    p = inxy->data;
    for( i = 0; i < inxy->count-1; i++ ){
      r2 = (p+1)->x;
      r1 = p->x;
	    
      if( r2 != r1 ){
	buf = append_men(buf,p->y,(p+1)->y,r2-r1,p->comment);
      }else{
	/* skip (df,db,0) case */
      }
      p++;
    }
    buf = append_men(buf,p->y,0.0,0.0,"");
  }

  return buf;
}

int main( int argc, char* argv[])
{
  mensur* mensur;
  char* xypath;
  char c;
  struct xylist* xydata;

  while( (c=getopt(argc,argv,"hvn")) != EOF ){
    switch(c){
    case '?':
    case 'h':
      usage(message);
      break;
    case 'v':
      show_version(prgname);
      break;
    case 'n':
      no_comment = 1;
      break;
    default:
      break;
    }
  }	
    
  xypath = argv[optind];

  xydata = read_xy( xypath, !no_comment );

  mensur = xy2men(xydata);
  scale_men(mensur,0.001); /* mensurの単位はMeter */
    
  print_men( mensur, xydata->cmtstr );

  /* do not need memory clearing 
     dispose_men(mensur);
     dispose_xy(xydata);
  */

  return 0;
}


