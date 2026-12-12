/*
 * specfun.c
 * Special functions used by windimp.  They replace the former dependency on
 * the cephes math library: the Bessel functions come from GSL, the Struve
 * function H_1 is computed here.
 *
 * H_1(x), Abramowitz & Stegun 12.1.3 and 12.1.31 (DLMF 11.2.1, 11.6.1):
 *
 *   small x:  H_1(x) = sum_k (-1)^k (x/2)^(2k+2) / (Gamma(k+3/2) Gamma(k+5/2))
 *   large x:  H_1(x) = Y_1(x) + (2/pi) (1 + 1/x^2 - 3/x^4 + 45/x^6 - ...)
 *
 * The series is summed in long double; the asymptotic series is cut at its
 * smallest term.
 */
#include <math.h>
#include <float.h>
#include <gsl/gsl_sf_bessel.h>
#include "specfun.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Switch from the power series to the asymptotic series.  The series loses
 * digits by cancellation as x grows; with an 80-bit long double it stays
 * accurate further out.  Max abs error against mpmath for 0 < x <= 40:
 * 8.7e-12 (x87 long double), 1.1e-9 (long double == double); the former
 * cephes struve() had 5.5e-10. */
#ifndef STRUVE_X_ASYM
#if LDBL_MANT_DIG > DBL_MANT_DIG
#define STRUVE_X_ASYM 22.0
#else
#define STRUVE_X_ASYM 20.0
#endif
#endif

double wi_bessel_j1(double x)
{
  return gsl_sf_bessel_J1(x);
}

static double struve_h1_series(double x)
{
  long double h = (long double)x * 0.5L;
  long double h2 = h * h;
  /* first term: (x/2)^2 / (Gamma(3/2) Gamma(5/2)) = (x/2)^2 * 8/(3 pi) */
  long double term = h2 * 8.0L / (3.0L * (long double)M_PI);
  long double sum = term;
  int k;

  for (k = 0; k < 500; k++) {
    term *= -h2 / (((long double)k + 1.5L) * ((long double)k + 2.5L));
    sum += term;
    if (fabsl(term) <= 1e-19L * fabsl(sum))
      break;
  }
  return (double)sum;
}

static double struve_h1_asym(double x)
{
  double ix2 = 1.0 / (x * x);
  double term = 1.0, sum = 1.0, prev = INFINITY;
  int k;

  for (k = 1; k < 100; k++) {
    term *= (k - 0.5) * (1.5 - k) * 4.0 * ix2;
    if (fabs(term) >= prev)          /* the series starts to diverge */
      break;
    sum += term;
    prev = fabs(term);
    if (prev <= 1e-17 * fabs(sum))
      break;
  }
  return gsl_sf_bessel_Y1(x) + 2.0 / M_PI * sum;
}

double wi_struve_h1(double x)
{
  double ax = fabs(x);

  if (ax == 0.0)
    return 0.0;
  if (ax < STRUVE_X_ASYM)
    return struve_h1_series(ax);
  return struve_h1_asym(ax);
}

double wi_powi(double x, int n)
{
  double r = 1.0;
  unsigned int m = (n < 0) ? (unsigned int)(-(long)n) : (unsigned int)n;

  while (m) {
    if (m & 1u)
      r *= x;
    x *= x;
    m >>= 1;
  }
  return (n < 0) ? 1.0 / r : r;
}
