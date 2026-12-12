#include <stdio.h>
#include <complex.h>
#include <math.h>

#ifndef PI
#define PI 3.14159265358979323846
#endif 

#define VRATIO 3.3e-3 /* Fletcher & Rossing */
#define ARATIO 6.0e-5

int main( int argc , char* argv[])
{
    double c0,rho,rhoc0,v,aa,d,temperature,w,frq;
    double complex k,z;
    
    temperature = 24.0;

    /* temp°の場合の定数値(SI単位系) */
    c0 = 331.45 * sqrt(temperature / 273.16 + 1);
    rho = 1.2929 * ( 273.16 / (273.16 + temperature) );
    rhoc0 = rho * c0;
    d = 10.0e-3;
    
    for( frq = 1.25; frq <= 1000.0; frq +=1.25 ){
	v = c0 * (1 - VRATIO/d/sqrt(frq));
	aa = ARATIO * sqrt(frq)/d;
	w = 2*PI*frq;
	k = w/v - I*aa; 
	
	z = I * rhoc0 * ctan( k*1.0 );

	printf("%f,%e,%e,%f\n",frq,creal(z),cimag(z),20*log10(cabs(z)));
    }

    return 0;
}
