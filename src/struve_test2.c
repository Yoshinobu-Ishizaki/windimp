/*
 * for test of struve function
 */

#include <stdio.h>
/* #include "mconf.h" */
#include "calcimp_utils.h"

int main( int argc,char* argv[] )
{
    double x,y;
    while( scanf( "%lf",&x ) != EOF ){
	y = struve(x);
	printf( "%f\n",y );
    }

    return 0;
}

