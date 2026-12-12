/*
 * test program for polyfit.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <gsl/gsl_vector.h>

#include "xydata.h"
#include "polyfit.h"

int main( int argc, char* argv[] )
{
  struct xylist *xy;
  gsl_vector *y,*coef;
  char *fpath;
  unsigned int i;

  if( argc < 2 ){
    fprintf(stderr,"Usage: polyfittest \"file.xy\" \n");
    exit(0);
  }

  fpath = argv[1];

  xy = read_xy( fpath, 1 );

  y = gsl_vector_alloc(xy->count);

  for( i = 0; i < xy->count; i++ ){
    gsl_vector_set( y, i, xy->data[i].y );
  }

  coef = polyfit( y, 3 ); /* 2次関数フィット */
  
  printf( "coefs: ");
  for( i = 0; i < 3; i++ ){
    printf( "%f,", gsl_vector_get( coef,i ) );
  }
  printf( "\n");

  return 0;
}
