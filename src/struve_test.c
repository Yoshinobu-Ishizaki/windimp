/*
 * for test of struve function
 */

#include <stdio.h>
#include <math.h>
#include "cephes.h"
/* #include "calimp_utils.h" */

int main( int argc,char* argv[] )
{
    double x,y;
    while( scanf( "%lf",&x ) != EOF ){
	y = struve(1,x);
	printf( "%f\n",y );
    }

    return 0;
}

