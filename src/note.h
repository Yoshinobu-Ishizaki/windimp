#ifndef _NOTE_H_
#define _NOTE_H_

#ifdef __cplusplus
extern "C" {
#endif

/* note.c */
double nearest_eq_freq(double freq, double base);
double nth_eq_freq( double freq, int n, double bfrq );
void freq_to_note(double freq, double base, char *notename, double *cent, int *octave);
int freq_to_cent(double freq1, double base, double *out);
double cent_to_freq(double cent, double basefreq);
double note_to_cent(char *notestring, double cent);

#ifdef __cplusplus
}
#endif

#endif /* _NOTE_H_ */
