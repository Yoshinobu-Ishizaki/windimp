#include <stdio.h>
#include <stdlib.h>
#include "note.h"

double basefreq = 440.0;

int main( int argc, char* argv[] )
{

  double frq, base,cent;
  char notename[2];
  int oct;

  if( argv[2] != NULL )
    base = atof(argv[2]);
  else
    base = basefreq;

  if( argc < 2 ){
    fprintf(stderr, "notetest frq basefrq. basefrq can be omitted.\n");
    exit(255);
  }

  frq = atof(argv[1]);
  
  freq_to_note( frq, base, notename, &cent, &oct );

  printf( "%s,%f,%d\n", notename,cent,oct);

  return 0;
}
