/*
 * $Id: vergezrodet.c 3 2013-08-03 07:37:16Z yoshinobu $
 * 与えられたインパルスレスポンスファイルを使って、計算で吹鳴データを
 * 作成し、WAV ファイルに書き出すプログラム
 * Vergez & Rodetの論文に基づいているが、少しパラメータの与え方を変えてある
 */

#include "kutils.h"
#include "sound.h"
#include <limits.h>
#include <getopt.h>
#include <string.h>

extern int optind;
extern char* optarg;

#ifndef lint
static char vcid[] = "$Id: vergezrodet.c 3 2013-08-03 07:37:16Z yoshinobu $";
#endif /* lint */

/* #define LOGGING */ /* writes a large log of every time step */

/* globals */
#define DSIZE 4096
#define RHO 1.14235 /* density of air (36.0deg) */
char outname[256]; /* output file name */
double Pb = 2000.0;
double HLip = 0.01;
double WLip = 0.01;
double DLip = 0.01;
double nLip = 0.014;
double QLip = 10.0;
double ts = 0.2;
double fs = 440.0;
double CDia = 0.02;
double scalefactor = 1.0;

double dt = 0.0; /* jikan kizami */
unsigned long max_count,conv_num = 0; /* 0: the whole impulse response */

static char* message[] = {
    "usage",
    " vergezrodet [options] <impulse resp>",
    "与えられたインパルスレスポンスファイルを使って、",
    "計算で吹鳴データを作成し、WAV ファイルに書き出すプログラム。",
    "Vergez & Rodetの論文に基づいているが、少しパラメータの与え方を変えてある",
    "",
    "基本的には入力ファイルの拡張子を.wavに置き換えたファイルが作成される。",
    "音データ振幅の限界は呼気圧に等しくなるように取ってあるが",
    "低い音では限界を越える場合がある。",
    "その場合は-Sを指定することでS倍の限界値を設定することが出来る。",
    "",
    "options",
    "h : HELP表示",
    "v : VERSION表示",
    "o : デフォルトの代わりに出力ファイル名を指定する",
    "",
    "P : 呼気圧(Pa) default=2000(Pa)",
    "H : 唇受圧高(mm) default=10mm",
    "W : 唇受圧幅(mm) default=10mm",
    "n : 唇粘性(Ns/m) default=0.014",
    "Q : 唇Q値 default=10.0",
    "C : MPカップ直径 default=20mm",
    "t : 計算する時間間隔(s) default=0.2sec",
    "f : 唇共振周波数(Hz) default=440Hz",
    "S : 出力振幅の限界値の係数(限界=PxS Pa)",
    "N : レスポンスの畳み込みをする点数 default=0 (インパルス応答の全長)",
    "",
    "<impulse resp> : imp2implsで作成されたインパルス応答データ",
    "  このデータの時間刻みが計算の時間刻みとして使われる",
    NULL
};

void parse_opt(int argc,char* argv[])
{
    int c;

    while( ( c = getopt(argc,argv,"hvo:P:H:W:n:Q:C:t:f:S:N:")) != EOF ){
	switch(c){
	case 'h':
	    usage(message);
	    exit(0);
	    break;
	case 'v':
	    fprintf(stderr,"vergezrodet %s\n",vcid);
	    exit(0);
	    break;
	case 'o':
	    strcpy(outname,optarg);
	    break;
	case 'S':
	    scalefactor = atof(optarg);
	    break;
	case 'P':
	    Pb = atof(optarg);
	    break;
	case 'H':
	    HLip = atof(optarg) / 1000.0;
	    break;
	case 'W':
	    WLip = atof(optarg) / 1000.0;
	    break;
	case 'n':
	    nLip = atof(optarg);
	    break;
	case 'Q':
	    QLip = atof(optarg);
	    break;
	case 'C':
	    CDia = atof(optarg)*0.001;
	    break;
	case 't':
	    ts = atof(optarg);
	    break;
	case 'f':
	    fs = atof(optarg);
	    break;
	case 'N':
	    conv_num = atol(optarg);
	    break;
	}
    }
}

/*
 * read impulse response data 
 */
double* read_ires(FILE *in,double* delta, unsigned long *num)
{
    char str[MAX_LINE_BUF],*s;
    double *buf,x,y;
    unsigned long count,i=0;

    buf = m_malloc( sizeof(double) * DSIZE );
    if( buf == NULL ){
	fprintf(stderr,"cant allocate memory\n");
	exit(255);
    }
    count = DSIZE;

    fgetstr(str,MAX_LINE_BUF,in); /* skip first line */
    while( fgetstr(str,MAX_LINE_BUF,in) != NULL ){
	s = strtok(str,",");
	if( s != NULL ){
	    x = atof(s);
	    s = strtok(NULL,",");
	    y = ( s != NULL ) ? atof(s) : 0.0; /* line without a comma */
	}
	buf[i] = y;
	if( i == 1 )
	    *delta = x;

	i++;

	if( i == count ){
	    count += DSIZE;
	    buf = m_realloc( buf, sizeof(double) * count );
	    if( buf == NULL ){
		fprintf(stderr,"memory full\n");
		exit(255);
	    }
	}
    }

    *num = i;
    return buf;
}

/*
 * calculate blew sound 
 */
double* calc_blow(double *ires ,unsigned long nires)
{
    unsigned long i,j,rate,done=0;
    double *pl,*ul;
    double x,p,u,mm,x1,x2,mL,kL,T,A,B;
    
#ifdef LOGGING
    FILE* logfile;
    logfile = fopen("vergezrodet.log","w");
    fprintf(logfile,"time,x,u,p\n");
#endif

    max_count = ts/dt;
    pl = m_malloc( sizeof(double) * max_count );
    ul = m_malloc( sizeof(double) * max_count );

    mL = nLip*QLip/PI2/fs;
    kL = nLip*QLip*PI2*fs;
    T = mL + nLip*dt + kL*dt*dt;
    A = WLip*HLip;
    B = WLip/(PI*0.25*CDia*CDia)*sqrt(2/RHO);
    /* B = WLip*sqrt(2/RHO); */

    for(i = 0 ; i < max_count ; i++){
	/* LOOP */
	if( i == 0 ){
	    x1 = x2 = 0.0;
	    p = 0.0;
	}else{
	    x2 = x1;
	    x1 = x;
	    p = pl[i-1];
	}
	
	/* Vergez & Rodet  model */
	x = ( A*dt*dt*(Pb-p) + (2*mL+nLip*dt)*x1 - mL*x2 )/T;
	u = B*x*sqrt( fabs(Pb-p) );
	if( Pb < p )
	    u = -u;
	if( x < 0 ){
	    x = 0.0;
	    u = 0.0;
	}
	ul[i] = u;
	mm = MIN((i+1),nires);
	
	for( p = 0.0, j = 0 ; j < mm; j++ ){
	    p += ires[j]*ul[i-j];
	}
	pl[i] = p*dt;

#ifdef LOGGING
	fprintf(logfile,"%e,%e,%e,%e\n",(double)i*dt,x,u,p);
#endif
	/* message */
	rate = i*100/max_count; 
	if( rate > done*5  ){/* 5% kizami */
	    fprintf(stderr,"%lu of %lu was done(%lu%%).\n",i,max_count,done*5);
	    done++; 
	}
    }
    
#ifdef LOGGING
    fclose(logfile);
#endif
    return pl;
}

int16* double_to_int16( double* data, double sf,unsigned long num )
{
    unsigned long i;
    int16 *out;

    out = malloc( sizeof(int16) * num );
    if( out == NULL ){
	fprintf(stderr,"cant assign memory to blow16\n");
	exit(255);
    }
    
    for( i = 0; i < num; i++ ){
	/* chop too large data */
	if( data[i] > sf )
	    out[i] = SHRT_MAX;
	else if ( data[i] < -sf )
	    out[i] = SHRT_MIN;
	else
	    out[i] = -data[i]/sf*SHRT_MIN; /* see limits.h */
    }

    return out;
}

int main( int argc, char* argv[])
{
    char* fname,*s,header[1024];
    FILE *fin,*fout;
    double *ires,*blow;
    int16 *blow16;
    unsigned long ires_num;
    SoundInfo common;

    /* nen no tame */
    strcpy(outname,"");

    parse_opt(argc,argv);
    fname = argv[optind];

    fin = fopen(fname,"r");
    if( fin == NULL ){
	fprintf(stderr,"cant open file %s\n",fname);
	exit(255);
    }
    
    if( strlen(outname) == 0 ){
	strcpy(outname,fname);
	s = strrchr(outname,'.');
	if( s == NULL ){
	    strcat(outname,".wav");
	}else{
	    strcpy(s,".wav");
	}
    }
    /* printf("%s\n",outname); */
    
    ires = 
	read_ires(fin,&dt,&ires_num); /* memory is allocated automatically */
    fclose(fin);

#if 0
    printf("count = %ld, dt = %.8e \n",ires_num,dt );
    for( i = 0 ; i < ires_num; i++ ){
	printf("%f\n",ires[i]);
    }
#endif
    
    /* do calc */
    /* never read past the response (the default 2048 did at 4000 Hz) */
    if( conv_num == 0 || conv_num > ires_num )
      conv_num = ires_num;
    blow = calc_blow(ires,conv_num);

#if 0
    logfile = fopen("vergezrodet.log","w");
    for(i = 0 ; i < max_count; i++ ){
	fprintf(logfile,"%.10f,%.10f\n",(double)i*dt,blow[i]);
    }
    fclose(logfile);
#endif

    /* make int16 data */
    blow16 = double_to_int16( blow, Pb*scalefactor, max_count );

    /* make SoundInfo */
    common.numChannels = 1;
    common.numSampleFrames = max_count;
    common.sampleSize = 16;
    common.sampleRate = 1/dt;
    
    fout = fopen(outname,"wb");
    if( fout == NULL ){
	fprintf(stderr,"cant open %s to write\n",outname);
	exit(255);
    }
    
    sprintf(header,"Pb:%f,HLip:%f,DLip:%f,WLip:%f,nLip:%f,QLip:%f,ts:%f,f:%f,num:%s",Pb,HLip,DLip,WLip,nLip,QLip,ts,fs,fname);

    write_wav(fout,&common,blow16,header);
    fclose(fout);

    return 0;
}

