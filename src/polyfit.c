/*
 * $Id: polyfit.c 3 2013-08-03 07:37:16Z yoshinobu $
 * GSLを使ったN次多項式関数フィットと関連ルーチン。
 * 階数 p を与えると次数 p-1 の多項式でデータを近似する。
 * y = a0 + a1*x + a2*x^2 + ... + a(p-1)*x^(p-1)
 * x の範囲は、n = 2m-1 点のデータに対して= [-m,m]とする。
 */

#include <stdio.h>
#include <gsl/gsl_multifit.h>
#include <gsl/gsl_roots.h>

/* 
 * y: data ( length n = 2m-1 )
 * returns newly allocated vector of coefficients of polynominal function ( length = rank )
 */
gsl_vector* polyfit( gsl_vector* y, int rank)
{
  int err = 0;
  int n,m,i,j;
  double x,chisq;
  gsl_matrix *X,*C;
  gsl_vector *coef;

  n = y->size;
  m = n/2;

  X = gsl_matrix_alloc(n,rank);
  C = gsl_matrix_alloc(rank,rank);
  coef = gsl_vector_alloc( rank );

  /* set data matrix */
  x = -m;
  for( i = 0; i < n; i++ ){
    gsl_matrix_set(X,i,0,1.0);
    for( j = 1; j < rank; j++ ){
      gsl_matrix_set( X,i,j,pow(x,j) );
    }
    x += 1.0;
  }

  gsl_multifit_linear_workspace *work = gsl_multifit_linear_alloc (n, rank);
  err = gsl_multifit_linear(X,y, coef, C, &chisq, work);

  gsl_multifit_linear_free(work);
  gsl_matrix_free(X);
  gsl_matrix_free(C);

#if DEBUG
  printf( "fit coeficients: %f", gsl_vector_get(coef,0) );
  for( i = 1; i < rank; i++ ){
    printf( ",%f", gsl_vector_get(coef,i) );
  }
  printf("\n");

  printf("chi square = %f\n", chisq );

  printf("x, y, f(x)\n");
  j = -m;
  for( i = 0; i < n; i++ ){
    printf("%d,%f,%f\n", j, gsl_vector_get(y,i), polyfunc(coef,j) );
    j++;
  }
#endif

  return coef;
}

/* 
 * 1階微分の係数を返す
 */
gsl_vector* poly1d(gsl_vector* coef)
{
  size_t i,n;
  gsl_vector *coef1d;

  n = coef->size;
  
  coef1d = gsl_vector_alloc( n-1 );
  for( i = 0; i < n-1; i++ ){
    gsl_vector_set( coef1d, i, gsl_vector_get( coef, i+1 ) * ( i+1 ) );
  }

  return coef1d;
}

double polyf( double x, void* params )
{
  int i,n;
  double y; 
  gsl_vector *coef = (gsl_vector*)params;

  n = coef->size;

  y = gsl_vector_get(coef,n-1) * x;
  for( i = n-2; i > 0; i-- ){
    y = x * ( gsl_vector_get( coef,i ) + y );
  }
  y += gsl_vector_get( coef,0 );
  
  return y;
}

double polyd( double x, void* params )
{
  size_t n,i;
  double y;
  gsl_vector* coef = (gsl_vector*)params;

  n = coef->size;

  y = gsl_vector_get(coef,n-1) * x * (double)(n-1);
  for( i = n-2; i > 1; i-- ){
    y = x * ( gsl_vector_get(coef,i) * ((double)i) + y );
  }
  y += gsl_vector_get(coef,1);
  
  return y;
}

void polyfdf( double x, void* params, double *y, double *dy )
{
  *y = polyf( x, params );
  *dy = polyd( x, params );
}

int polyroot( gsl_vector *coef, double *outx )
{
  double x0,x;
  int st, i, imax = 100;
  gsl_root_fdfsolver *s;
  gsl_function_fdf FDF;

  FDF.f = &polyf;
  FDF.df = &polyd;
  FDF.fdf = &polyfdf;
  FDF.params = coef;

  x = 0.0; /* initial guess; was read uninitialized before */
  s = gsl_root_fdfsolver_alloc( gsl_root_fdfsolver_newton );
  gsl_root_fdfsolver_set (s, &FDF, x);
  
  i = 0;
  do{
    i++;
    st = gsl_root_fdfsolver_iterate (s);
    x0 = x;
    x = gsl_root_fdfsolver_root (s);
    st = gsl_root_test_delta (x, x0, 0, 1e-3);

  }while( st == GSL_CONTINUE && i < imax );
  
  gsl_root_fdfsolver_free (s);

  *outx = x;

  return st;
}

/*
 * find local minima/maxima of polynominal 
 */
int polypeak( gsl_vector *coef, double *x, double *y )
{
  int st;
  gsl_vector *coef1d;

  coef1d = poly1d( coef ); /* 1階微分係数 */
  st = polyroot( coef1d, x );
  
  *y = polyf( *x, coef );
  
  gsl_vector_free( coef1d );

  return st;
}

void peak_search( gsl_vector* v, int deg, double *x, double *y )
{
  gsl_vector *coef;

  coef = polyfit( v, deg+1 ); /* deg次関数でカーブフィット */
  polypeak( coef, x, y );

  gsl_vector_free( coef );
}
