/*
 * specfun.h
 * Special functions used by windimp (replaces the former cephes-lib).
 */
#ifndef SPECFUN_H
#define SPECFUN_H

/* Bessel function of the first kind, order 1 (GSL). */
double wi_bessel_j1(double x);

/* Struve function H_1(x) for x >= 0 (H_1 is even: H_1(-x) = H_1(x)). */
double wi_struve_h1(double x);

/* x to the integer power n (n may be negative). */
double wi_powi(double x, int n);

#endif
