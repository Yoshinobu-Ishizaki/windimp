/****************************************************************************
 * プラクティスデジタル信号処理p.180,見て分かるデジタル信号処理p.107より
 * fft計算とその逆fftをするプログラム
 * $Id: fft.c 3 2013-08-03 07:37:16Z yoshinobu $	 
 ****************************************************************************/

#ifndef lint
static char vcid[] = "$Id: fft.c 3 2013-08-03 07:37:16Z yoshinobu $";
#endif /* lint */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kutils.h"
#include "fft.h"

/* #define DEBUG 1 */

int fft_bitr( int bit,int r)
{
  int i,bitr;

  bitr = 0;
  for(i = 0; i < r; i++){
    bitr <<= 1;
    bitr |= ( bit & 1 );
    bit >>= 1;
  }
  return bitr;
}

void fft_swap( double complex *d0,double complex *d1)
{
  complex a;

  a = *d0;
  *d0 = *d1;
  *d1 = a;
}

int fft_resize( int N,double complex* indata )
{
  int i,n,r;
  complex* data,*buf;
  size_t csize;
  /* 
   * データの個数が2の冪乗になるように配列のサイズを変更し、余りの部分は0で埋める。
   * 元々のサイズが2の冪乗なら何もしない
   */

  /* N = 2 ^ m : mとして2の乗数になる数を計算 */
  r = 0;
  i = N - 1;
  while( i > 0 ){
    i >>= 1;
    r++;
  }
  n = 1 << r;

  if( n != N ){
	csize = sizeof( double complex );
	
	/* 0で埋められた配列 */
	data = (double complex*)calloc( n , csize );

	memcpy( data,indata, csize*N );
	buf = indata;
	indata = data;
	data = buf;

	free(indata);
  }

  return n;
}

int fft( int N,double complex* indata,double complex** outdata )
{
  return fft_core( N,indata,outdata,0 );
}

int ifft( int N,double complex* indata,double complex** outdata )
{
  return fft_core( N,indata,outdata,1 );
}

int fft_core( int n,double complex* indata,double complex** outdata,int inverse )
{
  int N,k,r,i,j,j1,j2,p,k1,bit;
  complex *z;
  double a,b,dN,arg,deg,c,s;

  /* N = 2 ^ m : mとして2の乗数になる数を計算 */
  r = 0;
  i = n - 1;
  while( i > 0 ){
    i >>= 1;
    r++;
  }
  N = 1 << r; /* Nの計算 */

  z = (*outdata) = malloc( sizeof(double complex) * N );
  memcpy( z,indata,sizeof(double complex) * n );

  /* サイズのチェック(リサイズする) */
  /* N = fft_resize( N,outdata ); */
#ifdef DEBUG
  for( i = 0; i < N; i++ ){
	printf( "%.6g,%.6g\n",z[i].r,z[i].i);
  }
#endif

  deg = 2.0 * PI / N;

  j2 = N;
  k = 0;
  j1 = r - 1;
  /* FFTの実行 */
  for( j = 0; j < r; j++){
    j2 /= 2;
    for(;;){
      for( i = 0; i < j2; i++,k++){
	  p = k >> j1;
	  bit = fft_bitr(p,r);
	  arg = deg * bit;
		c = cos( arg );
		s = sin( arg );
		k1 = k + j2;

		if( !inverse ){
		  a = creal(z[k1]) * c + cimag(z[k1]) * s;
		  b = cimag(z[k1]) * c - creal(z[k1]) * s;
		}else{
		  a = creal(z[k1]) * c - cimag(z[k1]) * s;
		  b = cimag(z[k1]) * c + creal(z[k1]) * s;
		}
		z[k1] = creal(z[k]) - a + I * (cimag(z[k]) - b);
		z[k] = creal(z[k]) + a + I * (cimag(z[k]) + b);
		/* printf( "%d\n",k ); */
      }
      k += j2;
	  /* printf( "k,j2:%d,%d\n",k,j2); */
      if( k >= N )	break;
    }
    k = 0;
    j1--;
	/* printf("j,r:%d,%d\n",j,r); */
  }

  /* bitの反転 */
  for( k = 0; k < N; k++){
    bit = fft_bitr(k,r);
    if( bit > k )
	  fft_swap(&z[k],&z[bit]);
  }

  /* printf("fft success\n"); */

  /* IFFTのとき */
  if( inverse ){
	dN = 1 / ((double)N) ;
	for( k = 0; k < N; k++ ){
	  z[k] = z[k] * dN;
	}
  }

  return N; /* new size */
}

