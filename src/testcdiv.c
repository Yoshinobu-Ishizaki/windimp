
#include <stdio.h>
#include <complex.h>
#include "mconf.h"

int main(void)
{
    double complex a,b,c;

    /*
    a.r = 1; a.i = 0;
    b.r = 0; b.i = 1;
    */

    a = 1.0 + 0.0 * I;
    b = 0.0 + I;

    /*cdiv(&b,&a,&c);*/
    c = a/b;
    /* printf( "%f,%f\n",c.r,c.i ); */
    printf( "%f,%f,\n",creal(c),cimag(c));

}

