/******************************************************************************
 * 見て分かるディジタル信号処理 p.75より
 * Y.Isizaki
 * 98/05/06
 ******************************************************************************/
/* 	$Id: window.c 3 2013-08-03 07:37:16Z yoshinobu $	 */

#include <stdio.h>
/* #include <math.h> */

#include "kutils.h"

void hanning( int len,double *data)
{
  int i;
  double *p,s;

  s = 2 * PI / (len-1);

  p = data;
  for( i = 0; i < len; i++,p++){
    *p *= (0.5 - 0.5 * cos( i * s ));
  }
}

void hamming( int len,double* data)
{
  int i;
  double *p,s;

  s = 2 * PI / (len-1);

  p = data;
  for( i = 0; i < len; i++,p++){
	*p *= ( 0.54 - 0.46 * cos( s * i ) );
  }
}

void blackman( int len,double* data)
{
  int i;
  double *p,s;
  
  s = 2 * PI / (len-1);

  p = data;
  for( i = 0; i < len; i++,p++ ){
	*p *= ( 0.42 - 0.5 * cos( i * s ) + 0.08 * cos( 2 * i * s ));
  }
}
