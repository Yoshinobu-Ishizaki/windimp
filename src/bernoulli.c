/*
 * $Id: bernoulli.c 3 2013-08-03 07:37:16Z yoshinobu $
 * 与えられたインパルスレスポンスファイルを使って、計算で吹鳴データを
 * 作成し、WAV ファイルに書き出すプログラム
 * blowと異なりアパチュア部でのbernoulliの法則のみを使う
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
static char vcid[] = "$Id: bernoulli.c 3 2013-08-03 07:37:16Z yoshinobu $";
#endif /* lint */

/* globals */
#define DSIZE 4096
#define RHO 1.14235 /* density of air (36.0deg) */
#define PA_MIN 20.0E-6

char outname[256]; /* output file name */
double Pb;
double dB = 80.0;
double ts = 0.2;
double fp = 440.0;
double decay_time = 0.02;
double scalefactor = 10.0;

double *pl,*ul; /* calculated data */
unsigned int conv_num = 0; /* 0: the whole impulse response */
double dt = 0.0; /* jikan kizami */
unsigned long max_count;

static char* message[] = {
    "usage",
    " bernoulli -[options] <impulse resp>",
    "与えられたインパルスレスポンスファイルを使って、",
    "計算で吹鳴データを作成し、WAV ファイルに書き出すプログラム。",
    "blowと異なり唇のモデルは使わずアパチュア部でのbernoulliの法則だけを使う",
    "但し駆動音波としてPbexp(-t/T)cos(2pi f t)の存在を仮定している。",
    "基本的には入力ファイルの拡張子を.wavに置き換えたファイルが作成される。",
    "音データ振幅の限界は呼気圧に等しくなるように取ってあるが",
    "低い音では限界を越える場合がある。",
    "その場合は-Sを指定することでS倍の限界値を設定することが出来る。",
    "",
    "<options>",
    "h : HELP表示",
    "v : VERSION表示",
    "o : デフォルトの代わりに出力ファイル名を指定する",
    "",
    "t : 計算する時間間隔(s) default=0.2sec",
    "P : 駆動音圧の振幅値(dBPa) default=80dBPa)",
    "f : 駆動周波数(Hz) default=440Hz",
    "T : 強制振動の緩和時間 default=0.02s",
    "N : 畳み込み積分対象のポイント数 default=0 (インパルス応答の全長)",
    "S : 出力振幅の限界値の係数(限界=PxS Pa) default=10",
    "",
    "<impulse resp> : imp2implsで作成されたインパルス応答データ",
    "  このデータの時間刻みが計算の時間刻みとして使われる",
    NULL
};

void parse_opt(int argc,char* argv[])
{
    int c;

    while( ( c = getopt(argc,argv,"hvo:S:P:t:f:T:N:")) != EOF ){
	switch(c){
	case 'h':
	    usage(message);
	    exit(0);
	    break;
	case 'v':
	    fprintf(stderr,"bernoulli %s\n",vcid);
	    exit(0);
	    break;
	case 'o':
	    strcpy(outname,optarg);
	    break;
	case 'S':
	    scalefactor = atof(optarg);
	    break;
	case 'P':
	    dB = atof(optarg);
	    break;
	case 't':
	    ts = atof(optarg);
	    break;
	case 'T':
	    decay_time = atof(optarg);
	    break;
	case 'f':
	    fp = atof(optarg);
	    break;
	case 'N':
	    conv_num = atoi(optarg);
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
 * calculate bernoulli sound
 * 駆動音圧としてP = e(-t/T)cos(wt)を仮定するが、
 * これが従う強制振動方程式の駆動力に-pを入れることで
 * フィードバック機構を盛り込んでいる 
 * P + 2nu P' + kP'' = -p
 */
double* calc_bernoulli(double *ires ,unsigned long nires)
{
    unsigned long i,j,rate,done=0;
    double p,u,mm,P;
    double nu,k,P1,P2;/* P1,P2はPの１つ前と２つ前*/
    double bunbo,bunsi,t;

#ifdef LOGGING
    FILE* logfile;
    logfile = fopen("bernoulli.log","w");
    fprintf(logfile,"tm,u,p\n");
#endif

    nu = 1/decay_time;
    k = pow(PI2*fp,2) + pow(nu,2);
    bunbo = dt*dt*k + 2*nu*dt +1;

    for(i = 0 ; i < max_count ; i++){
	if( i == 0 )
	    p = 0.0;
	else
	    p = pl[i-1];
	
	t = (double)i*dt;

	/* 駆動音圧 */
	if( i == 0 )
	    P = Pb*exp(-nu*t)*cos(PI2*fp*t);
	if( i == 1 ){
	    P1 = P;
	    P = Pb*exp(-nu*t)*cos(PI2*fp*t);
	}else{
	    P2 = P1;
	    P1 = P;
	    /* 大体駆動力の1/(nu PI2 fp)になるので。
	       100を掛けておくと丁度良い */
	    /* ??? */
	    bunsi = -(dt*dt*nu*PI2*fp*p -2*(1+dt*nu)*P1 + P2 ); 
	    P = bunsi/bunbo;
	}

	u = 0.005*sqrt( 2/RHO*fabs(P-p) );
	if( P < p ){
	    u = -u;
	    /* u = 0.0; この方がより部分音を発生しやすい */
	}
	ul[i] = u;
	mm = MIN((i+1),nires);
	
	for( p = 0.0, j = 0 ; j < mm; j++ ){
	    p += ires[j]*ul[i-j];
	}
	p *= dt;
	pl[i] = p;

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

double dB_to_Pa( double x )
{
    double y;

    y = pow(10,x/20.0) * PA_MIN;
    return y;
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
    
    Pb = dB_to_Pa(dB);
    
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
    calc_bernoulli(ires,conv_num);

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
    
    sprintf(header,"Pb:%f,ts:%f,frq:%f,ires:%s",Pb,ts,fp,fname);

    write_wav(fout,&common,blow16,header);
    fclose(fout);

    return 0;
}

