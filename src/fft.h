#ifndef _FFT_H_
#define _FFT_H_

#include <complex.h>

/* fft.c */
int fft(int N, double complex *indata, double complex **outdata);
int ifft(int N, double complex *indata, double complex **outdata);
int fft_core(int n, double complex *indata, double complex **outdata, int inverse);

#endif /* _FFT_H_ */
