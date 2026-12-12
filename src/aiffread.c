/*
 * $Id: aiffread.c 3 2013-08-03 07:37:16Z yoshinobu $
 * test program for reading aiff file
 */

#include "aiff.h"

int main( int argc, char *argv[])
{
    char *path,header[1024];
    FILE *fin;
    int16 *data;
    CommonChunk common;
    unsigned long pts,i;

    if( argc < 2 ){
	fprintf(stderr,"aiffread <file.aiff>\n");
	exit(-1);
    }

    /* data = (int16*)m_malloc(sizeof(int16)*32768); */

    path = argv[1];
    fin = fopen(path,"r");
    if( fin == NULL ){
	fprintf(stderr,"cannot open %s\n",path);
	exit(-1);
    }
    data = readaiff(fin,&common,header);
    fclose(fin);
    if( data == NULL ){
	fprintf(stderr,"no sound data found in %s\n",path);
	exit(-1);
    }

    pts = common.numSampleFrames * common.numChannels;
    for( i = 0; i < pts; i++){
	printf("%lu,%d\n",i,data[i]);
    }
    
    return 0;
}
