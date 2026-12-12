/*
 * specfun_test.c
 * Print x, H_1(x), J_1(x) at fixed points.  The regression test compares the
 * output with reference values computed by mpmath (tests/gen_specfun_ref.py).
 */
#include <stdio.h>
#include "specfun.h"

int main(void)
{
  static const double xs[] = {
    0.001, 0.1, 0.5, 1.0, 2.0, 5.0, 10.0, 15.0, 19.9, 20.1,
    21.9, 22.1, 25.0, 30.0, 50.0, 100.0, 200.0
  };
  size_t i;

  for (i = 0; i < sizeof(xs) / sizeof(xs[0]); i++)
    printf("%g,%.15e,%.15e\n", xs[i], wi_struve_h1(xs[i]), wi_bessel_j1(xs[i]));
  printf("powi,%.15e,%.15e\n", wi_powi(1.5, 7), wi_powi(-2.0, -3));
  return 0;
}
