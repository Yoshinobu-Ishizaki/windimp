/*
 * struve.c
 * struve関数を計算する
 */

#include <math.h>
/* #include "calcimp.h" */

/* for TurboLinux */
#ifndef PI
 #ifdef M_PI
  #define PI M_PI
 #else
  #define PI 3.14159265358979323846
 #endif
#endif
#define PI2 (PI*2)

#define MIN_DIFF 1.0E-10

double struve( double x )
{
    int i;
    double dy = -2 / PI;
    double y = 0;

    for( i=1;;i++ ){
	dy *= ( (-1)*pow(x,2) / ((2*i+1)*(2*i-1)) );
	y += dy;
	if( fabs( dy ) < MIN_DIFF ){
	    /* printf( "%.6f,%.6g\n",dy,MIN_DIFF ); */
	    break;
	}
    }
    return y;
}
