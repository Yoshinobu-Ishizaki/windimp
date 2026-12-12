/* 
 * $Id: men2xy.c 3 2013-08-03 07:37:16Z yoshinobu $
 */

#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>

#include "zmensur.h"

extern int optind;
extern char* optarg;
extern char filecomment[];

int show_stair = 0;
int no_comment = 0;
double hokan_step = 0.0;

static char prgname[] = "men2xy";

static char* message[] = {
  "Usage : men2xy [OPTION]... \"file.men\"",
  "与えたメンズールファイルをXY形式に変換し、標準出力に書き出す。",
  "",
  " -h : このヘルプを表示して終了する",
  " -v : ヴァージョンを表示し修了する。",
  " -n : 一行目をコメントではなくデータとして処理する。",
  " -s : 断差を表示する。メンズールファイルの4列目に\'*\'が",
  "      記入してあるとそこにも断差表示を入れる。",
  " -p x : 分割刻み x で大きな要素を分割する。",
  NULL
};

int main( int argc, char* argv[])
{
  mensur* mensur;
  char* menpath;
  char c;

  while( (c=getopt(argc,argv,"hsnvp:")) != EOF ){
    switch(c){
    case '?':
    case 'h':
      usage(message);
      break;
    case 'v':
      show_version(prgname);
      break;
    case 's':
      show_stair = 1;
      break;
    case 'n':
      no_comment = 1;
      break;
    case 'p':
      hokan_step = atof(optarg)/1000.0; /* unit mm -> m */
      break;
    }
  }	
    
  menpath = argv[optind];
  mensur = read_mensur(menpath);

  if( hokan_step > 0.0 )
    hokan_men( get_first_men(mensur), hokan_step );

  print_men_xy(mensur,filecomment,show_stair);

  return 0;
}


