/* 
 * $Id: note.c 3 2013-08-03 07:37:16Z yoshinobu $
 * Functions for handling note name <-> freq conversion etc.
 */

#include <stdio.h>
#include <string.h>

#include "config.h"

#ifdef HAVE_LIBMD 
#include "mconf.h" /* cephes */
#else
#include <math.h> /* standard math library */
#endif

#include "kutils.h"
#include "note.h"

static char* NoteNames[] = {
  "A","Bb","B","C","Db","D","Eb","E","F","Gb","G","Ab"
};

/*
 * calc nearest equal-temperament frequency
 */
double nearest_eq_freq( double freq, double bfrq )
{
  double c;

  c = 12.0 * log2( freq/bfrq );
  
  return bfrq * pow(2, round(c)/12.0 );
}

/*
 * 
 */
double nth_eq_freq( double freq, int n, double bfrq )
{
  double f;

  f = freq * n;
  return nearest_eq_freq( f, bfrq );
}

/*
 * convert freq to notename, rest cent and octave 
 */
void freq_to_note( double freq, double bfrq, char* notename, double* cent ,int* octave )
{
  double c;
  int id,n;

  c = 1200.0 * log2( freq/bfrq );
  id = round( c/100 );
  n = id % 12; /* number of note */
  if( n < 0 )
    n += 12;
  
  strcpy( notename,NoteNames[n] );

  if( id < 0 && n != 0 )
    *octave = id/12 -1 ;
  else
    *octave = id/12;

  *cent = c - id*100.0;

  if( *cent > 50 )
    *cent = 100 - *cent;

}

/*
 * return cent of freq1/bfrq
 */
int freq_to_cent( double freq1, double bfrq, double* out )
{
  if( bfrq != 0.0 ){
    *out = 1200.0 * log2( freq1/bfrq );
    return 0;
  }else{
    fprintf(stderr,"Divide by zero at %s:%d\n",__FILE__,__LINE__);
    return -1;
  }
}

/* 
 * calc freq from base freq and cent offset 
 */
double cent_to_freq( double cent, double basefreq )
{
  double ratio; 
  
  ratio = pow( 2.0, cent/1200.0 );
  return ratio * basefreq;
}

/* 
 * convert note string and cent to absolute cent
 * notestring are A, C#, d db' e''' so on
 */
double note_to_cent( char* notestring, double cent )
{
  double abscent = 0.0;
  
  fprintf(stderr,"note_to_cent not implemented yet.\n");
  /* first find appropriate notename and its octave */

  return abscent;
}


