/*
 * $Id: snps.c 3 2013-08-03 07:37:16Z yoshinobu $
 * 与えられたインパルスレスポンスの微分ファイルを使って、計算で吹鳴データを
 * 作成し、WAV ファイルに書き出すプログラム
 * bernuilliのプログラムと似ているが、アパチュア部の断面積が1-cosで駆動されていると仮定し、
 * 計算を行う。また、音圧の逐次計算に微分されたインパルスレスポンスを使う。
 */

/*
 * 2004.05.10
 * やっぱうまく行かない。計算が発散する。
 */

#include "kutils.h"
#include "sound.h"
#include <limits.h>
#include <getopt.h>
#include <string.h>

/* #define LOGGING */ /* writes a large log of every time step */

extern int optind;
extern char* optarg;

#ifndef lint
static char vcid[] = "$Id: snps.c 3 2013-08-03 07:37:16Z yoshinobu $";
#endif /* lint */

/* globals */
#define DSIZE 4096
#define RHO 1.14235 /* density of air (36.0deg) */
#define PA_MIN 20.0E-6

char outname[256]; /* output file name */
double Pb = 1000.0;
double ts = 0.2;
double fp = 440.0;
double scalefactor = 10.0;
double sratio = 0.1;

double *pl,*ul; /* calculated data */
unsigned int conv_num = 0; /* 0: the whole impulse response */
double dt = 0.0; /* jikan kizami */
unsigned long max_count;

static char* message[] = {
    "usage",
    " snps -[options] <differential impulse resp>",
    "与えられたインパルスレスポンスの微分ファイルを使って、",
    "計算で吹鳴データを作成し、WAV ファイルに書き出すプログラム。",
    "",
    "アパチュアでの断面積がカップ入口断面積比でsigma * ( 1 - cos(w t))の形であると仮定。",
    "基本的には入力ファイルの拡張子を.wavに置き換えたファイルが作成される。",
    "音データ振幅の限界は呼気圧に等しくなるように取ってあるが",
    "低い音では限界を越える場合がある。",
    "その場合は-Sを指定することでS倍の限界値を設定することが出来る。",
    "",
    "インパルスレスポンスの微分は\"imp2impls -d\"にて生成しておくこと。",
    "",
    "<options>",
    "h : HELP表示",
    "v : VERSION表示",
    "o : デフォルトの代わりに出力ファイル名を指定する",
    "",
    "p : 呼気圧(Pa) default=1kPa",
    "s : アパチュアのカップに対する断面積比 default = 0.1",
    "f : 駆動周波数(Hz) default=440Hz",
    "t : 計算する時間間隔(s) default=0.2sec",
    "n : 畳み込み積分対象のポイント数 default=0 (インパルス応答の全長)",
    "r : 出力振幅の限界値の係数(限界=PxS Pa) default=10",
    "",
    "<impulse resp> : imp2implsで作成されたインパルス応答データ",
    "  このデータの時間刻みが計算の時間刻みとして使われる",
    NULL
};

void parse_opt(int argc,char* argv[])
{
    int c;

    while( ( c = getopt(argc,argv,"hvo:s:p:t:f:n:r:")) != EOF ){
	switch(c){
	case 'h':
	    usage(message);
	    exit(0);
	    break;
	case 'v':
	    fprintf(stderr,"snps %s\n",vcid);
	    exit(0);
	    break;
	case 'o':
	    strcpy(outname,optarg);
	    break;
	case 's':
	    sratio = atof(optarg);
	    break;
	case 'p':
	    Pb = atof(optarg);
	    break;
	case 't':
	    ts = atof(optarg);
	    break;
	case 'f':
	    fp = atof(optarg);
	    break;
	case 'n':
	    conv_num = atoi(optarg);
	    break;
	case 'r':
	    scalefactor = atof(optarg);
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

    buf = malloc( sizeof(double) * DSIZE );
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
	    buf = realloc( buf, sizeof(double) * count );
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
 */
double* calc_snps(double *ires ,unsigned long nires)
{
    unsigned long i,j,rate,done=0;
    double p,u,mm;
/* P1,P2はPの１つ前と２つ前*/
    double t;

#ifdef LOGGING
    FILE* logfile;
    logfile = fopen("snps.log","w");
    fprintf(logfile,"tm,u,p\n");
#endif

    for(i = 0 ; i < max_count ; i++){
	if( i == 0 )
	    p = 0.0;
	else{
	    mm = MIN(i,nires);
	    p = 0.0;
	    
	    for( j = 0 ; j < mm; j++ ){
		p += ires[j]*ul[i-1-j];
	    }
	    p *= (dt*dt);
	    p += pl[i-1];
	    
	    pl[i] = p;
	    
	}
	t = (double)i*dt;
	
	/* カップでの粒子速度(念のためにfabsを取っておく) */
	u = sratio * ( 1 - cos(PI2 * fp * t )) * sqrt( 2/RHO * fabs(Pb - p));
	
	if( Pb < p ){
	    u = -u;
	    /* u = 0.0; この方がより部分音を発生しやすい */
	}
	ul[i] = u;
	
#ifdef LOGGING
	fprintf(logfile,"%e,%e,%e\n",(double)i*dt,u,p);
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
    double *ires;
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
    max_count = ts/dt;
    pl = m_malloc( sizeof(double) * max_count );
    ul = m_malloc( sizeof(double) * max_count );
    /* never read past the response (the default 2048 did at 4000 Hz) */
    if( conv_num == 0 || conv_num > ires_num )
      conv_num = ires_num;
    calc_snps(ires,conv_num);

#if 0
    for(i = 0 ; i < max_count; i++ ){
	printf("%.10f\n",pl[i]);
    }
#endif

    /* make int16 data */
    blow16 = double_to_int16( pl, Pb*scalefactor, max_count );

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
    
    sprintf(header,"Pb:%f,ts:%f,frq:%f,sratio:%f,ires:%s",Pb,ts,fp,sratio,fname);

    write_wav(fout,&common,blow16,header);
    fclose(fout);

    return 0;
}

