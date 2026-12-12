/*
 * for test of bessel function
 */

#include <stdio.h>
#include <math.h>
#include "cephes.h" /* cephes libraryを利用する */
/* #include "calimp_utils.h" */

int main( int argc,char* argv[] )
{
    double x,y;
    while( scanf( "%lf",&x ) != EOF ){
	/* y = bessel(x); */
	y = j1(x);
	printf( "%f\n",y );
    }

    return 0;
}
