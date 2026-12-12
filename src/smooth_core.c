/*
 * $Id: smooth_core.c 3 2013-08-03 07:37:16Z yoshinobu $
 */

/* #include <math.h> */
#include "kutils.h"
#include "xydata.h"
/*#include "mconf.h"*/
#include "fft.h"

void smooth( double *in, int n ,int width)
{
    int i;
    double *p,w,a,b;
    double complex *indata,*kern,*outfft;
    double complex *infft,*kernfft,*outdata;
    double complex *ca,*cb,*cc;

    w = width;

    indata = malloc( sizeof(double complex) *n );
    kern = malloc( sizeof(double complex) * n );

    for( ca = indata, p = in; ca < indata + n; ca++,p++)
	*ca = *p;
    
    /* 畳み込みの核 */
    a = 1/sqrt(2*PI)/w;
    b = n/2;
    for( ca = kern,i = 0; ca < kern + n; ca++,i++ ){
	#if 1
	if( i < b )
	    *ca = a * exp(-0.5*pow(i/w,2));
	else
	    *ca = a * exp(-0.5*pow((i-n)/w,2));
	#else
	*ca = 1/n;
	#endif
    }
    
    fft( n,indata,&infft );
    fft( n,kern,&kernfft );

    outfft = malloc( sizeof(double complex) * n );    
    for( i = 0,cc = outfft,ca = infft,cb = kernfft; i < n; 
	 i++,ca++,cb++,cc++){
	#if 1
	*cc = *ca * *cb;
	#else
	*cc = *ca;
	#endif
    }

    ifft( n, outfft,&outdata );

    /* in data を置き換える */
    for( i = 0,ca = outdata,p = in; i < n; i++,ca++,p++){
	*p = creal( *ca );
    }
}

/* 
 * smoothing xy 
 * kernel function is gausian
 */
struct xylist* smooth_xy( struct xylist* inxy, int width )
{
    int i,j,r,n,n1,n2,N;
    double *data,*p;
    struct xy *q;
    struct xylist* out;

    r = 0;
    n = inxy->count;
    i = n; /* 普通ならn-1だがここではnにとる*/
    while( i > 0 ){
	i >>= 1;
	r++;
    }
    N = 1 << r; /* Nはinxyのデータ個数より大きく2のべきな数 */
    if( N - n < 2 * width )
	N <<= 1;

    out = malloc( sizeof( struct xylist));
    out->count = n;
    out->data = malloc(sizeof(struct xy) * n);
    
    data = malloc( sizeof(double) * N );

    n1 = (N-n)/2;
    n2 = N - n - n1;
    for( j = 0; j < 2; j++){
	/* copy data */
	p = data + n1;
	for( i = 0,q = inxy->data; i < n; i++,q++){
	    *p++ = j == 0 ? q->x : q->y;
	}
	for( p = data + n1 -1; p >= data; p--){
	    /* *p = *(p+1) * 2 - *(p+2); *//*ジャギーなデータのときに良くない*/
	    *p = *(p+1);
	}
	for( i = 0, p = data + n1 + n; i < n2; i++,p++){
	    /* *p = *(p-1) * 2 - *(p-2); */
	    *p = *(p-1);
	}
	
	smooth( data, N ,width );

	for( i = 0, q = out->data, p = data + n1; i < n; i++,q++,p++){
	    if( j == 0 )
		q->x = *p;
	    else
		q->y = *p;
	}
    }

    return out;
}

