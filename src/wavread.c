/*
 * wavread (formerly aiffread)
 * print the samples of a WAV or AIFF file as "index,value"
 */

#include <stdlib.h>
#include "sound.h"

int main( int argc, char *argv[])
{
    char *path;
    FILE *fin;
    int16 *data;
    SoundInfo common;
    unsigned long pts,i;

    if( argc < 2 ){
	fprintf(stderr,"wavread <file.wav|file.aiff>\n");
	exit(255);
    }

    /* data = (int16*)m_malloc(sizeof(int16)*32768); */

    path = argv[1];
    fin = fopen(path,"rb");
    if( fin == NULL ){
	fprintf(stderr,"cannot open %s\n",path);
	exit(255);
    }
    data = read_sound(fin,&common,NULL);
    fclose(fin);
    if( data == NULL ){
	fprintf(stderr,"no sound data found in %s\n",path);
	exit(255);
    }

    pts = common.numSampleFrames * common.numChannels;
    for( i = 0; i < pts; i++){
	printf("%lu,%d\n",i,data[i]);
    }
    
    return 0;
}
