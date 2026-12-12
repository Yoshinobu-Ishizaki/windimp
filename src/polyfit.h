#ifndef _POLYFIT_
#define _POLYFIT_

#include <gsl/gsl_vector.h>

/* polyfit.c */
gsl_vector *polyfit(gsl_vector *y, int rank);
gsl_vector *poly1d(gsl_vector *coef);
double polyf(double x, void *params);
double polyd(double x, void *params);
void polyfdf(double x, void *params, double *y, double *dy);
int polyroot(gsl_vector *coef, double *outx);
int polypeak(gsl_vector *coef, double *x, double *y);
void peak_search(gsl_vector *v, int deg, double *x, double *y);

#endif /* _POLYFIT_ */
