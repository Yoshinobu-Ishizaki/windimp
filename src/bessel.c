/*
 * bessel.c
 * １次の第１種ベッセル関数値を計算する
 */

#include <math.h>

#define MIN_DIFF 1.0E-10

double bessel( double x )
{
    int i;
    double dy;
    double y = 0;

    for( i=0;;i++ ){
	if( i == 0 ){
	    dy = x/2;
	}else{
	    dy *= ( (-1)*pow(x,2) / ((2*(i+1))*(2*i)) );
	}
	y += dy;

	if( fabs( dy ) < MIN_DIFF ){
	    /* printf( "%.6f,%.6g\n",dy,MIN_DIFF ); */
	    break;
	}
    }
    return y;
}

