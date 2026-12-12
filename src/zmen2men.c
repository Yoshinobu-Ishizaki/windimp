/*
 * $Id: zmen2men.c 3 2013-08-03 07:37:16Z yoshinobu $
 * zmensur形式をmensur形式に変換して出力する
 */

#include "kutils.h"
#include "zmensur.h"
#include <stdio.h>

extern char filecomment[];
extern struct menlist* mensur_list;
extern struct varlist* variable_list;
extern double rho,rhoc0,c0;

// double c0,rho,rhoc0; /* do not use but must be defined */

int main(int argc, char* argv[])
{
    char* path = argv[1];
    mensur* men;

    men = read_mensur(path);
    print_men(men,filecomment);

    return 0;
}
